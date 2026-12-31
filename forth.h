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

// add new "complex" operations that should be handled by the forth runtime
// here and add an entry to the `forth_builtin` switch dispatcher
#define BUILTIN_WORDS    \
	X(POP,        ".")     \
	X(SHOW,       ".s")    \
	X(TEST_OPEN,  "T{")    \
	X(TEST_ARROW, "->")    \
	X(TEST_CLOSE, "}T")

enum {
	B_DUMMY_ENTRY_BEFORE_FIRST = PRIMITIVE_COUNT - 1, // set correct constant values
#define X(id, name) B_##id,
	BUILTIN_WORDS
#undef X
	BUILTIN_COUNT
};

static const Str builtin_names[] = {
#define X(id, name) [B_##id - PRIMITIVE_COUNT] = STR_LIT(name),
	BUILTIN_WORDS
#undef X
};

Cell builtin_find_index(Str w);

Cell builtin_find_index(Str w);
void forth_init(Forth *f, u08 *mem, Cell size, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str txt);
void forth_eval_word(Forth *f, Str w);
Str forth_next_word(Forth *f);
bool parse_number(Str word, Cell *out);
void forth_print_number(Forth *f, Cell n);
void forth_builtin(void *ctx, Cell p);
Str forth_error_text(VM_Error error);

#ifdef  FORTH_IMPLEMENTATION

Str forth_error_text(VM_Error error)
{
	switch(error.code)
	{
#define X(id, code, text) case ERROR_##id: { return STR_LIT(text); } break;
	ERROR_KINDS
#undef X
	}
	assert(0 && "Error_Kind, unreachable");
}

Cell builtin_find_index(Str w)
{
	for (isz i=0; i<PRIMITIVE_COUNT; ++i)
	{
		if (str_eq(primitive_names[i], w))
		{
			return (Cell)i;
		}
	}
	for (isz i=0; i<BUILTIN_COUNT - PRIMITIVE_COUNT; ++i)
	{
		if (str_eq(builtin_names[i], w))
		{
			return PRIMITIVE_COUNT + (Cell)i;
		}
	}
	return -1;
}

void forth_init(Forth *f, u08 *mem, Cell size, Sink sink, void *ctx)
{
	UNUSED(mem);
	UNUSED(size);
	vm_init(&f->vm, mem, size, 0, forth_builtin, f);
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
		if (vm_error(&f->vm))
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
			f->sink(f->ctx, forth_error_text(*vm_error(&f->vm)));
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

bool stacks_equal(const VM *vm, Cell *b, isz b_n)
{
	if (vm_depth(vm) != b_n)
		return false;
	for (isz i=0; i<b_n; ++i)
		if (vm_cell(vm, i) != b[i])
			return false;
	return true;
}

// signature of `VM_Extern` requires `void *`
void forth_builtin(void *ctx, Cell p)
{
	Forth *f = ctx;
	switch (p)
	{
	case B_POP:
	{
		Cell x = vm_pop(&f->vm);
		if (!vm_error(&f->vm))
		{
			forth_print_number(f, x);
		}
		break;
	}
	case B_SHOW:
	{
		for (isz i=0; i<vm_depth(&f->vm); ++i)
		{
			Cell x = vm_cell(&f->vm, i);
			forth_print_number(f, x);
		}
		break;
	}
	case B_TEST_OPEN:
	{
		f->got_depth = 0;
		vm_clear(&f->vm);
		break;
	}
	case B_TEST_ARROW:
	{
		for (isz i=0; i<vm_depth(&f->vm); ++i)
		{
			f->got[i] = vm_cell(&f->vm, i);
		}
		f->got_depth     = vm_depth(&f->vm);
		vm_clear(&f->vm);
		break;
	}
	case B_TEST_CLOSE:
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
			vm_fail(&f->vm, ERROR_WRONG_RESULT, 0, 0);
		}
		break;
	}
	default: TRAP();
	}
}

void forth_eval_word(Forth *f, Str w)
{
	Cell out = 0;
	Cell builtin_idx = builtin_find_index(w);
	if (builtin_idx >= 0)
	{
		vm_op(&f->vm, builtin_idx);
	}
	else if (parse_number(w, &out))
	{
		vm_push(&f->vm, out);
	}
	else
	{
		vm_fail(&f->vm, ERROR_UNDEFINED_WORD, 0, 0);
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
