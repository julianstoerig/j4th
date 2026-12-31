#pragma once
#include "base.h"

enum {
	STACK_SIZE  = 64,
};

typedef i32 Cell;
typedef u32 UCell;

typedef void (*VM_Extern)(void *ctx, Cell op);

typedef struct {
	i32 code;
	Cell a, b;
} VM_Error;

typedef struct {
	Cell stack[STACK_SIZE];
	isz depth;
	VM_Error error;
	VM_Extern ext;
	void *ctx;
} VM;

// add new "primitive" operations that should be handled by the stack machine
// here and add an entry to the `vm_op` switch dispatcher.
#define PRIMITIVE_WORDS    \
	X(ADD,        "+"     )\
	X(SUB,        "-"     )\
	X(MUL,        "*"     )\
	X(DIV,        "/"     )\
	X(MOD,        "mod"   )\
	X(DROP,       "drop"  )\
	X(DUP,        "dup"   )\
	X(SWAP,       "swap"  )\
	X(OVER,       "over"  )\
	X(ROT,        "rot"   )\
	X(LROT,       "-rot"  )\
	X(EQ,         "="     )\
	X(NEQ,        "<>"    )\
	X(LT,         "<"     )\
	X(GT,         ">"     )\
	X(LEQ,        "<="    )\
	X(GEQ,        ">="    )\
	X(ZERO,       "0="    )\
	X(NEG,        "0<"    )\
	X(POS,        "0>"    )\
	X(AND,        "and"   )\
	X(OR,         "or"    )\
	X(XOR,        "xor"   )\
	X(INVERT,     "invert")\
	X(LSHIFT,     "lshift")\
	X(RSHIFT,     "rshift")

enum {
#define X(id, name) P_##id,
	PRIMITIVE_WORDS
#undef X
	PRIMITIVE_COUNT
};

static const Str primitive_names[] = {
#define X(id, name) [P_##id] = STR_LIT(name),
	PRIMITIVE_WORDS
#undef X
};

// Error codes from the Forth 2012 Standard where applicable
#define ERROR_KINDS                               \
	X(STACK_OVERFLOW,    -3, "stack overflow"  )  \
	X(STACK_UNDERFLOW,   -4, "stack underflow" )  \
	X(DIV_BY_ZERO,      -10, "division by zero")  \
	X(UNDEFINED_WORD,   -13, "undefined word"  )  \
	X(WRONG_RESULT,    -257, "wrong result"   )   \

enum {
#define X(id, code, text) ERROR_##id = (code),
	ERROR_KINDS
#undef X
};

void vm_init(VM *vm, u08 *mem, Cell size, Cell dict_start, VM_Extern ext, void *ctx);

bool vm_valid(const VM *vm);

void vm_push(VM *vm, Cell c);

Cell vm_pop(VM *vm);

isz vm_depth(const VM *vm);

Cell vm_cell(const VM *vm, isz idx);

void vm_fail(VM *vm, i32 code, Cell a, Cell b);

const VM_Error *vm_error(const VM *vm);

void vm_clear(VM *vm);

void vm_op(VM *vm, Cell op);

#ifdef  VM_IMPLEMENTATION

void vm_init(VM *vm, u08 *mem, Cell size, Cell dict_start, VM_Extern ext, void *ctx)
{
	UNUSED(mem);
	UNUSED(size);
	UNUSED(dict_start);
	vm->ext = ext;
	vm->ctx = ctx;
	for (isz i=0; i<STACK_SIZE; ++i)
		vm->stack[i] = 0;
	vm->depth = 0;
	vm->error = (VM_Error){0};
}

bool vm_valid(const VM *vm)
{
	return (
		(0 <= vm->depth && vm->depth <= STACK_SIZE)
	);
}

void vm_push(VM *vm, Cell c)
{
	if (vm->depth >= STACK_SIZE)
	{
		vm_fail(vm, ERROR_STACK_OVERFLOW, 0, 0);
		return;
	}
	vm->stack[vm->depth++] = c;
}

Cell vm_pop(VM *vm)
{
	if (!vm->depth)
	{
		vm_fail(vm, ERROR_STACK_UNDERFLOW, 0, 0);
		return 0;
	}
	return vm->stack[--vm->depth];
}

isz vm_depth(const VM *vm)
{
	return vm->depth;
}

Cell vm_cell(const VM *vm, isz idx)
{
	assert(0 <= idx && idx < vm->depth);
	Cell cell = vm->stack[idx];
	return cell;
}

void vm_fail(VM *vm, i32 code, Cell a, Cell b)
{
	if (vm->error.code) return;
	vm->error.code = code;
	vm->error.a = a;
	vm->error.b = b;
}

const VM_Error *vm_error(const VM *vm)
{
	if (vm->error.code)
		return &vm->error;
	return NULL;
}

void vm_clear(VM *vm)
{
	vm->depth = 0;
	vm->error = (VM_Error){0};
}

Cell c_to_forth_bool(bool b)
{
	return b ? -1 : 0;
}

void vm_op(VM *vm, Cell op)
{
	assert(vm_valid(vm));
	switch (op)
	{
	case P_ADD:
	{
		UCell top  = vm_pop(vm);
		UCell bot  = vm_pop(vm);
		UCell ures = bot + top;
		Cell  res  = (Cell)ures; 
		vm_push(vm, res);
		break;
	}
	case P_SUB:
	{
		UCell top  = vm_pop(vm);
		UCell bot  = vm_pop(vm);
		UCell ures = bot - top;
		Cell  res  = (Cell)ures; 
		vm_push(vm, res);
		break;
	}
	case P_MUL:
	{
		UCell top  = vm_pop(vm);
		UCell bot  = vm_pop(vm);
		UCell ures = bot * top;
		Cell  res  = (Cell)ures; 
		vm_push(vm, res);
		break;
	}
	case P_DIV:
	{
		Cell top = vm_pop(vm);
		Cell bot   = vm_pop(vm);
		Cell res = 0;
		if (top == 0)
		{
			vm_fail(vm, ERROR_DIV_BY_ZERO, 0, 0);
		}
		else if (top == -1)
		{
			UCell ures = -(UCell)bot;
			res = (Cell)ures;
		}
		else
		{
			res = bot / top;
		}
		vm_push(vm, res);
		break;
	}
	case P_MOD:
	{
		Cell top = vm_pop(vm);
		Cell bot   = vm_pop(vm);
		Cell res = 0;
		if (top == 0)
		{
			vm_fail(vm, ERROR_DIV_BY_ZERO, 0, 0);
		}
		else if (top == -1)
		{
			res = 0;
		}
		else
		{
			res = bot % top;
		}
		vm_push(vm, res);
		break;
	}
	case P_DROP:
	{
		(void)vm_pop(vm);
		break;
	}
	case P_DUP:
	{
		Cell x = vm_pop(vm);
		for (isz i=0; i<2; ++i)
			vm_push(vm, x);
		break;
	}
	case P_SWAP:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		vm_push(vm, top);
		vm_push(vm, bot);
		break;
	}
	case P_OVER:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		vm_push(vm, bot);
		vm_push(vm, top);
		vm_push(vm, bot);
		break;
	}
	case P_ROT:
	{
		Cell top = vm_pop(vm);
		Cell mid = vm_pop(vm);
		Cell bot = vm_pop(vm);
		vm_push(vm, mid);
		vm_push(vm, top);
		vm_push(vm, bot);
		break;
	}
	case P_LROT:
	{
		Cell top = vm_pop(vm);
		Cell mid = vm_pop(vm);
		Cell bot = vm_pop(vm);
		vm_push(vm, top);
		vm_push(vm, bot);
		vm_push(vm, mid);
		break;
	}
	case P_EQ:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot == top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_NEQ:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot != top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_LT:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot < top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_GT:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot > top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_LEQ:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot <= top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_GEQ:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		bool res = bot >= top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_ZERO:
	{
		Cell top = vm_pop(vm);
		bool res = 0 == top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_NEG:
	{
		Cell top = vm_pop(vm);
		bool res = 0 > top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_POS:
	{
		Cell top = vm_pop(vm);
		bool res = 0 < top;
		vm_push(vm, c_to_forth_bool(res));
		break;
	}
	case P_AND:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		Cell res = top & bot;
		vm_push(vm, res);
		break;
	}
	case P_OR:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		Cell res = top | bot;
		vm_push(vm, res);
		break;
	}
	case P_XOR:
	{
		Cell top = vm_pop(vm);
		Cell bot = vm_pop(vm);
		Cell res = top ^ bot;
		vm_push(vm, res);
		break;
	}
	case P_INVERT:
	{
		Cell top = vm_pop(vm);
		Cell res = ~top;
		vm_push(vm, res);
		break;
	}
	case P_LSHIFT:
	{
		UCell top = vm_pop(vm);
		UCell bot = vm_pop(vm);
		Cell res = top < 32 ? bot << top : 0;
		vm_push(vm, res);
		break;
	}
	case P_RSHIFT:
	{
		UCell top = vm_pop(vm);
		UCell bot = vm_pop(vm);
		Cell res = top < 32 ? bot >> top : 0;
		vm_push(vm, res);
		break;
	}
	default:
		// since the VM does not know the op, it may be either a
		// complex op of the forth runtime, or an error.
		// since the VM does not know, it must dispatch to forth
		vm->ext(vm->ctx, op);
	}
	assert(vm_valid(vm));
}

#endif//VM_IMPLEMENTATION
