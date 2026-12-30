#pragma once 
#include "base.h"
#include "vm.h"

typedef struct Forth Forth;
typedef void (*Sink)(void *ctx, Str bytes);

enum {
	TRACE_SIZE  = 16,
	TRACE_WIDTH = 16,
};

typedef struct {
	Cell stack[TRACE_WIDTH];
	isz  stack_n;
	Str  w;
} TraceRow;

struct Forth {
	VM vm;
	TraceRow trace[TRACE_SIZE];
	isz  trace_n;
	Cell got[STACK_SIZE];
	isz got_depth;
	Str s; // remaining program
	Sink sink;
	void *ctx;
};

#define PRIMITIVE_WORDS    \
	X(POP,        ".")     \
	X(SHOW,       ".s")    \
	X(ADD,        "+")     \
	X(SUB,        "-")     \
	X(MUL,        "*")     \
	X(DIV,        "/")     \
	X(MOD,        "mod")   \
	X(DROP,       "drop")  \
	X(DUP,        "dup")   \
	X(SWAP,       "swap")  \
	X(OVER,       "over")  \
	X(ROT,        "rot")   \
	X(LROT,       "-rot")  \
	X(EQ,         "=")     \
	X(NEQ,        "<>")    \
	X(LT,         "<")     \
	X(GT,         ">")     \
	X(LEQ,        "<=")    \
	X(GEQ,        ">=")    \
	X(ZERO,       "0=")    \
	X(NEG,        "0<")    \
	X(POS,        "0>")    \
	X(AND,        "and")   \
	X(OR,         "or")    \
	X(XOR,        "xor")   \
	X(INVERT,     "invert")\
	X(LSHIFT,     "lshift")\
	X(RSHIFT,     "rshift")\
	X(TEST_OPEN,  "T{")    \
	X(TEST_ARROW, "->")    \
	X(TEST_CLOSE, "}T")

enum {
#define X(id, name) P_##id,
	PRIMITIVE_WORDS
#undef X
	P_COUNT
};

static const Str primitive_names[] = {
#define X(id, name) [P_##id] = STR_LIT(name),
	PRIMITIVE_WORDS
#undef X
};

isz primitive_find_index(Str w);

void forth_init(Forth *f, u08 *mem, Cell size, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str txt);
void forth_eval_word(Forth *f, Str w);
Str forth_next_word(Forth *f);
bool parse_number(Str word, Cell *out);
void forth_print_number(Forth *f, Cell n);

#ifdef  FORTH_IMPLEMENTATION
isz primitive_find_index(Str w)
{
	for (isz i=0; i<P_COUNT; ++i)
	{
		if (str_eq(primitive_names[i], w))
		{
			return i;
		}
	}
	return -1;
}

void forth_init(Forth *f, u08 *mem, Cell size, Sink sink, void *ctx)
{
	UNUSED(mem);
	UNUSED(size);
	vm_init(&f->vm, mem, size, 0, NULL, ctx);
	f->s = (Str){0};
	f->sink  = sink;
	f->ctx   = ctx;
}

bool parse_number(Str word, Cell *out)
{
	i64 t = 0;
	bool success = parse_i64(&word, &t);
	if (INT32_MIN <= t && t <= INT32_MAX && success && !word.len)
	{
		*out = (Cell)t;
		return true;
	}
	return false;
}

void forth_print_number(Forth *f, Cell n)
{
#define PRINT_NUMBER_BUF_SIZE 256
	u08 buf[PRINT_NUMBER_BUF_SIZE] = {0};
	i64 x = n;
	Str s = fmt_i64(buf, PRINT_NUMBER_BUF_SIZE, x);
	f->sink(f->ctx, s);
	f->sink(f->ctx, STR_LIT(" "));
}

bool forth_eval(Forth *f, Str txt)
{
	f->s = txt;
	f->trace_n = 0;
	for (Str w=forth_next_word(f); w.len; w=forth_next_word(f))
	{
		forth_eval_word(f, w);
		if (vm_error(&f->vm).len)
		{
			f->sink(f->ctx, STR_LIT("\n[ERROR] Traceback:\n"));
			if (f->trace_n > TRACE_SIZE)
				f->sink(f->ctx, STR_LIT("...\n"));
			Str lpadding = STR_LIT("                "); // 16 ' '
			isz rows_to_print = f->trace_n;
			if (rows_to_print > TRACE_SIZE) rows_to_print = TRACE_SIZE;
			isz oldest_row = 0;
			if (f->trace_n > TRACE_SIZE) oldest_row = f->trace_n % TRACE_SIZE;
			for (isz _i=0; _i<rows_to_print; ++_i)
			{
				isz i = (oldest_row + _i) % TRACE_SIZE;
				isz npadding = 10 - f->trace[i].w.len;
				if (npadding < 1) npadding = 1;
				lpadding.len = npadding;
				f->sink(f->ctx, f->trace[i].w);
				f->sink(f->ctx, lpadding);

				for (isz j=0; j<f->trace[i].stack_n; ++j)
				{
					forth_print_number(f, f->trace[i].stack[j]);
				}

				f->sink(f->ctx, STR_LIT("\n"));
			}

			f->sink(f->ctx, w);
			f->sink(f->ctx, STR_LIT(" ? "));
			f->sink(f->ctx, vm_error(&f->vm));
			f->sink(f->ctx, STR_LIT("\n"));
			vm_clear(&f->vm);
			return false;
		}
		else
		{
			TraceRow *row = &f->trace[f->trace_n++ % TRACE_SIZE];
			row->w = w;
			row->stack_n = vm_depth(&f->vm);
			if (row->stack_n > TRACE_WIDTH) row->stack_n = TRACE_WIDTH;
			for (isz i=0; i<row->stack_n; ++i)
			{
				row->stack[i] = vm_cell(&f->vm, i);
			}
		}
	}
	return true;
}

Cell c_to_forth_bool(bool b)
{
	return b ? -1 : 0;
}

bool stacks_equal(const VM *vm, Cell *b, isz b_n)
{
	if (vm_depth(vm) != b_n)
		return false;
	for (isz i=0; i<b_n; ++i)
		if (vm_cell(vm, i) != b[i])
			return false;
	return true;
}

void forth_primitive(Forth *f, isz p)
{
	switch (p)
	{
	case P_POP:
	{
		Cell x = vm_pop(&f->vm);
		if (!vm_error(&f->vm).len)
		{
			forth_print_number(f, x);
		}
		break;
	}
	case P_ADD:
	{
		UCell top  = vm_pop(&f->vm);
		UCell bot  = vm_pop(&f->vm);
		UCell ures = bot + top;
		Cell  res  = (Cell)ures; 
		vm_push(&f->vm, res);
		break;
	}
	case P_SUB:
	{
		UCell top  = vm_pop(&f->vm);
		UCell bot  = vm_pop(&f->vm);
		UCell ures = bot - top;
		Cell  res  = (Cell)ures; 
		vm_push(&f->vm, res);
		break;
	}
	case P_MUL:
	{
		UCell top  = vm_pop(&f->vm);
		UCell bot  = vm_pop(&f->vm);
		UCell ures = bot * top;
		Cell  res  = (Cell)ures; 
		vm_push(&f->vm, res);
		break;
	}
	case P_DIV:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot   = vm_pop(&f->vm);
		Cell res = 0;
		if (top == 0)
		{
			vm_fail(&f->vm, STR_LIT("division by zero"));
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
		vm_push(&f->vm, res);
		break;
	}
	case P_MOD:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot   = vm_pop(&f->vm);
		Cell res = 0;
		if (top == 0)
		{
			vm_fail(&f->vm, STR_LIT("division by zero"));
		}
		else if (top == -1)
		{
			res = 0;
		}
		else
		{
			res = bot % top;
		}
		vm_push(&f->vm, res);
		break;
	}
	case P_DROP:
	{
		(void)vm_pop(&f->vm);
		break;
	}
	case P_DUP:
	{
		Cell x = vm_pop(&f->vm);
		for (isz i=0; i<2; ++i)
			vm_push(&f->vm, x);
		break;
	}
	case P_SWAP:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		vm_push(&f->vm, top);
		vm_push(&f->vm, bot);
		break;
	}
	case P_OVER:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		vm_push(&f->vm, bot);
		vm_push(&f->vm, top);
		vm_push(&f->vm, bot);
		break;
	}
	case P_ROT:
	{
		Cell top = vm_pop(&f->vm);
		Cell mid = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		vm_push(&f->vm, mid);
		vm_push(&f->vm, top);
		vm_push(&f->vm, bot);
		break;
	}
	case P_LROT:
	{
		Cell top = vm_pop(&f->vm);
		Cell mid = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		vm_push(&f->vm, top);
		vm_push(&f->vm, bot);
		vm_push(&f->vm, mid);
		break;
	}
	case P_SHOW:
	{
		for (isz i=0; i<vm_depth(&f->vm); ++i)
		{
			Cell x = vm_cell(&f->vm, i);
			forth_print_number(f, x);
		}
		break;
	}
	case P_EQ:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot == top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_NEQ:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot != top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_LT:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot < top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_GT:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot > top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_LEQ:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot <= top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_GEQ:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		bool res = bot >= top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_ZERO:
	{
		Cell top = vm_pop(&f->vm);
		bool res = 0 == top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_NEG:
	{
		Cell top = vm_pop(&f->vm);
		bool res = 0 > top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_POS:
	{
		Cell top = vm_pop(&f->vm);
		bool res = 0 < top;
		vm_push(&f->vm, c_to_forth_bool(res));
		break;
	}
	case P_AND:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		Cell res = top & bot;
		vm_push(&f->vm, res);
		break;
	}
	case P_OR:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		Cell res = top | bot;
		vm_push(&f->vm, res);
		break;
	}
	case P_XOR:
	{
		Cell top = vm_pop(&f->vm);
		Cell bot = vm_pop(&f->vm);
		Cell res = top ^ bot;
		vm_push(&f->vm, res);
		break;
	}
	case P_INVERT:
	{
		Cell top = vm_pop(&f->vm);
		Cell res = ~top;
		vm_push(&f->vm, res);
		break;
	}
	case P_LSHIFT:
	{
		UCell top = vm_pop(&f->vm);
		UCell bot = vm_pop(&f->vm);
		Cell res = top < 32 ? bot << top : 0;
		vm_push(&f->vm, res);
		break;
	}
	case P_RSHIFT:
	{
		UCell top = vm_pop(&f->vm);
		UCell bot = vm_pop(&f->vm);
		Cell res = top < 32 ? bot >> top : 0;
		vm_push(&f->vm, res);
		break;
	}
	case P_TEST_OPEN:
	{
		f->got_depth = 0;
		vm_clear(&f->vm);
		break;
	}
	case P_TEST_ARROW:
	{
		for (isz i=0; i<vm_depth(&f->vm); ++i)
		{
			f->got[i] = vm_cell(&f->vm, i);
		}
		f->got_depth     = vm_depth(&f->vm);
		vm_clear(&f->vm);
		break;
	}
	case P_TEST_CLOSE:
	{
		if (stacks_equal(&f->vm, f->got, f->got_depth))
		{
			vm_clear(&f->vm);
		}
		else
		{
			f->sink(f->ctx, STR_LIT("expected:\n"));
			for (isz i=0; i<vm_depth(&f->vm); ++i)
				forth_print_number(f, vm_cell(&f->vm, i));
			f->sink(f->ctx, STR_LIT("\ngot:\n"));
			for (isz i=0; i<f->got_depth; ++i)
				forth_print_number(f, f->got[i]);
			f->sink(f->ctx, STR_LIT("\n"));
			vm_fail(&f->vm, STR_LIT("wrong result"));
		}
		break;
	}
	default: TRAP();
	}
}

void forth_eval_word(Forth *f, Str w)
{
	Cell out = 0;
	isz primitive_idx = primitive_find_index(w);
	if (primitive_idx >= 0)
	{
		forth_primitive(f, primitive_idx);
	}
	else if (parse_number(w, &out))
	{
		vm_push(&f->vm, out);
	}
	else
	{
		vm_fail(&f->vm, STR_LIT("unknown word"));
	}
}

Str forth_next_word(Forth *f)
{
	while (f->s.len && is_space(f->s.val[0]))
	{
		++f->s.val;
		--f->s.len;
	}
	Str w = f->s;
	isz l = 0;
	while (f->s.len && !is_space(f->s.val[0]))
	{
		++f->s.val;
		--f->s.len;
		++l;
	}
	w.len = l;
	return w;
}

#endif//FORTH_IMPLEMENTATION
