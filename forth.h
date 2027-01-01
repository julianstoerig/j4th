#pragma once
#include "base.h"

enum {
	VAL_STACK_SIZE = 64,
	RET_STACK_SIZE = 128,
};

typedef i32 Cell;
typedef u32 uCell;

typedef void (*Sink)(void *ctx, Str s);

typedef struct {
	Str in;
	Sink sink;
	void *ctx;
	u08 *mem;
	Cell vs[VAL_STACK_SIZE];
	Cell rs[RET_STACK_SIZE];
	isz vn;
	isz rn;
	Cell ip;
} Forth;

enum {
	BLK_NONE = 0,
	BLK_STATE = 4,
	BLK_DICT = 512,
	BLK_BASE = 8,
	BLK_DP = 12,
	BLK_LATEST = 16,
};

enum {
	FLAG_NONE   =      0,
	FLAG_IMM   = 1 << 0,
	FLAG_HID   = 1 << 1,
	FLAG_CWORD = 1 << 2, 
};

// MEMORY OFFSETS into a WORD in the BLOCK 
enum {
	WORD_NEXT = 0,
	WORD_FLAGS = 4,
	WORD_NAME_LEN = 5,
	WORD_NAME_VAL = 6,
};

// X(ID, name, doccomment, set_flags)
#define INTRINSICS\
	X(LIT, STR_LIT("(lit)"), "( -- x )", FLAG_CWORD)\
	X(EXIT, STR_LIT("exit"), "( R: code -- )", FLAG_CWORD)\
	X(DUP, STR_LIT("dup"), "( x -- x x )", FLAG_CWORD)\
	X(DROP, STR_LIT("drop"), "( x -- )", FLAG_CWORD)\
	X(SWAP, STR_LIT("swap"), "( x y -- y x )", FLAG_CWORD)\
	X(ADD, STR_LIT("+"), "( x y -- [x+y] )", FLAG_CWORD)\
	X(SUB, STR_LIT("-"), "( x y -- [x-y] )", FLAG_CWORD)\
	X(MUL, STR_LIT("*"), "( x y -- [x*y] )", FLAG_CWORD)\
	X(DIV, STR_LIT("/"), "( x y -- [x/y] )", FLAG_CWORD)\
	X(AND, STR_LIT("&"), "( x y -- [x&y])", FLAG_CWORD)\
	X(OR, STR_LIT("|"), "( x y -- [x|y])", FLAG_CWORD)\
	X(XOR, STR_LIT("^"), "( x y -- [x&y])", FLAG_CWORD)\
	X(NOT, STR_LIT("~"), "( x -- [~x])", FLAG_CWORD)\
	X(FETCH, STR_LIT("@"), "( code -- [*add])", FLAG_CWORD)\
	X(STORE, STR_LIT("!"), "( x code -- )", FLAG_CWORD)\
	X(PRINTCHAR, STR_LIT("printchar"), "( x -- )", FLAG_CWORD)\
	X(DEF_BEG, STR_LIT(":"), "( \"name\" -- )", FLAG_CWORD)\
	X(DEF_END, STR_LIT(";"), "( -- )", FLAG_CWORD | FLAG_IMM)

enum {
#define X(ID, name, doccomment, set_flags)\
	OP_##ID,
	INTRINSICS
#undef X
	OP_COUNT
};

Cell fetch(Forth *f, Cell code);
void store(Forth *f, Cell code, Cell x);
u08 fetch_byte(Forth *f, Cell code);
Str fetch_str(Forth *f, Cell code, isz len);
void store_byte(Forth *f, Cell code, u08 x);
void push(Forth *f, Cell x);
Cell pop(Forth *f);
void rpush(Forth *f, Cell x);
Cell rpop(Forth *f);

void comma(Forth *f, Cell x);
void comma_byte(Forth *f, u08 x);
void header(Forth *f, Str name, Cell flags);
Cell find(Forth *f, Str name);
Cell token_of(Forth *f, Cell header);
Str next_word(Forth *f);
bool number(Str word, Cell *out);

void gen_call(Forth *f, Cell token);
void gen_lit(Forth *f, Cell x);
void gen_exit(Forth *f);

void execute(Forth *f, Cell token);
void run(Forth *f, Cell token);

void forth_init(Forth *f, u08 *mem, Sink sink, void *ctx);
void forth_eval(Forth *f, Str line);

Cell align(Cell code);





#ifdef  FORTH_IMPLEMENTATION

Cell align(Cell code)
{
	assert(sizeof(Cell) == 4 && "If Cell size changes, this function must be changed to align to that new size.");
	return (code + 3) & ~0x03;
}

Cell fetch(Forth *f, Cell code)
{
	assert(0 <= code);
	Cell x;
	__builtin_memcpy(&x, f->mem + code, sizeof(Cell));
	return x;
}
void store(Forth *f, Cell code, Cell x)
{
	assert(0 <= code);
	__builtin_memcpy(f->mem + code, &x, sizeof(Cell));
}
u08 fetch_byte(Forth *f, Cell code)
{
	assert(0 <= code);
	u08 x = f->mem[code];
	return x;
}
void store_byte(Forth *f, Cell code, u08 x)
{
	assert(0 <= code);
	f->mem[code] = x;
}
Str fetch_str(Forth *f, Cell code, isz len)
{
	assert(0 <= code);

	Str s = {0};
	s.len = len;
	s.val = f->mem + code;
	return s;
}
void push(Forth *f, Cell x)
{
	assert(f->vn < VAL_STACK_SIZE);
	f->vs[f->vn++] = x;
}
Cell pop(Forth *f)
{
	assert(f->vn);
	Cell x = f->vs[--f->vn];
	return x;
}
void rpush(Forth *f, Cell x)
{
	assert(f->rn < RET_STACK_SIZE);
	f->rs[f->rn++] = x;
}
Cell rpop(Forth *f)
{
	assert(f->rn);
	Cell x = f->rs[--f->rn];
	return x;
}

void comma(Forth *f, Cell x)
{
	Cell dp = fetch(f, BLK_DP);
	store(f, dp, x);
	store(f, BLK_DP, dp + sizeof(Cell));
}
void comma_byte(Forth *f, u08 x)
{
	Cell dp = fetch(f, BLK_DP);
	store_byte(f, dp, x);
	store(f, BLK_DP, dp + sizeof(u08));
}
void header(Forth *f, Str name, Cell flags)
{
	Cell dp_old = fetch(f, BLK_DP);
	Cell latest = fetch(f, BLK_LATEST);
	comma(f, latest);
	assert(0 <= flags && flags < 1 << 8);
	comma_byte(f, (u08)flags);
	assert(0 < name.len && name.len < 1 << 5);
	comma_byte(f, (u08)name.len);
	for (isz i=0; i<name.len; ++i)
		comma_byte(f, name.val[i]);
	Cell dp = fetch(f, BLK_DP);
	dp = align(dp);
	store(f, BLK_DP, dp);
	store(f, BLK_LATEST, dp_old);
}
Cell find(Forth *f, Str name)
{
	Cell cur = fetch(f, BLK_LATEST);
	while (cur)
	{
		if (!(fetch_byte(f, cur + WORD_FLAGS) & FLAG_HID))
		{
			isz len = fetch_byte(f, cur + WORD_NAME_LEN);
			Str name_found = fetch_str(f, cur + WORD_NAME_VAL, len);
			if (str_eq(name, name_found))
				return cur;
		}
		cur = fetch(f, cur);
		assert(cur >= 0);
	}
	return 0; // no match found
}
Cell token_of(Forth *f, Cell header)
{
	assert(0 <= header);
	Cell len = (Cell)fetch_byte(f, header + WORD_NAME_LEN);  
	Cell code = header + WORD_NAME_VAL + len;
	code = align(code);
	u08 flags = fetch_byte(f, header + WORD_FLAGS);

	if (flags & FLAG_CWORD)
	{
		code = fetch(f, code);
		assert(0 <= code && code < OP_COUNT && "corrupted entry");
	}
	return code;
}

Str next_word(Forth *f)
{
	f->in = str_strip_left(f->in, is_space);
	Str w = str_take_left(f->in, is_space_not);
	f->in.len -= w.len;
	f->in.val += w.len;
	return w;
}
bool number(Str word, Cell *out)
{
	bool neg = false;
	if (word.len && word.val[0] == '-')
	{
		neg = true;
		--word.len;
		++word.val;
	}
	bool digit_found = false;
	uCell num = 0;
	while (word.len)
	{
		u08 c = word.val[0];
		if (!is_num(c))
		{
			digit_found = false;
			break;
		}
		digit_found = true;
		uCell digit = (uCell)c - '0';
		num = num * 10 + digit;
		--word.len;
		++word.val;
	}
	if (!digit_found)
		return false;
	if (neg)
		num = -num;
	Cell res = (Cell)num; // TODO: handle wrapping/out of range numbers
	*out = res;
	return true;
}

void gen_call(Forth *f, Cell token)
{
	comma(f, token);
}
void gen_lit(Forth *f, Cell x)
{
	comma(f, OP_LIT);
	comma(f, x);
}
void gen_exit(Forth *f)
{
	comma(f, OP_EXIT);
}

void execute(Forth *f, Cell token)
{
	switch (token)
	{
	case OP_LIT:
	{
		Cell lit = fetch(f, f->ip);
		push(f, lit);
		f->ip += sizeof(Cell);
	} break;
	case OP_EXIT:
	{
		Cell ip = rpop(f);
		f->ip = ip;
	} break;
	case OP_DUP:
	{
		Cell x = pop(f);
		push(f, x);
		push(f, x);
	} break;
	case OP_DROP:
	{
		pop(f);
	} break;
	case OP_SWAP:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		push(f, y);
		push(f, x);
	} break;
	case OP_ADD:
	{
		uCell x = (uCell)pop(f);
		uCell y = (uCell)pop(f);
		uCell z = x + y;
		Cell r = (Cell)z;
		push(f, r);
	} break;
	case OP_SUB:
	{
		uCell y = (uCell)pop(f);
		uCell x = (uCell)pop(f);
		uCell z = x - y;
		Cell r = (Cell)z;
		push(f, r);
	} break;
	case OP_MUL:
	{
		uCell x = (uCell)pop(f);
		uCell y = (uCell)pop(f);
		uCell z = x * y;
		Cell r = (Cell)z;
		push(f, r);
	} break;
	case OP_DIV:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = x / y;
		push(f, r);
	} break;
	case OP_AND:
	{
		Cell x = pop(f);
		Cell y = pop(f);
		Cell r = x & y;
		push(f, r);
	} break;
	case OP_OR:
	{
		Cell x = pop(f);
		Cell y = pop(f);
		Cell r = x | y;
		push(f, r);
	} break;
	case OP_XOR:
	{
		Cell x = pop(f);
		Cell y = pop(f);
		Cell r = x ^ y;
		push(f, r);
	} break;
	case OP_NOT:
	{
		Cell x = pop(f);
		Cell r = ~x;
		push(f, r);
	} break;
	case OP_FETCH:
	{
		Cell addr = pop(f);
		Cell r = fetch(f, addr);
		push(f, r);
	} break;
	case OP_STORE:
	{
		Cell addr = pop(f);
		Cell x = pop(f);
		store(f, addr, x);
	} break;
	case OP_PRINTCHAR:
	{
		Cell x = pop(f);
		u08 c = (u08)x;
		Str w = {.val=&c, .len=1};
		f->sink(f->ctx, w);
	} break;
	case OP_DEF_BEG:
	{
		Str name = next_word(f);
		header(f, name, FLAG_HID);
		store(f, BLK_STATE, -1);
	} break;
	case OP_DEF_END:
	{
		gen_exit(f);
		u08 flags = fetch_byte(f, fetch(f, BLK_LATEST) + WORD_FLAGS);
		flags &= ~FLAG_HID;
		store_byte(f, fetch(f, BLK_LATEST) + WORD_FLAGS, flags);
		store(f, BLK_STATE, 0);
	} break;
	default:
	{
		assert(token >= OP_COUNT);
		rpush(f, f->ip);
		f->ip = token;
		return;
	} break;
	}
}
void run(Forth *f, Cell token)
{
	Cell ip = f->ip;
	f->ip = 0;
	execute(f, token);
	while (f->ip)
	{
		Cell token = fetch(f, f->ip);
		f->ip += sizeof(Cell);
		execute(f, token);
	}
	f->ip = ip;
}

void forth_init(Forth *f, u08 *mem, Sink sink, void *ctx)
{
	assert((Cell)OP_COUNT <= BLK_DICT && "too many intrinsics / dictionary address too low");
	f->sink = sink;
	f->ctx = ctx;
	f->mem = mem;
	for (isz i=0; i<VAL_STACK_SIZE; ++i)
		f->vs[i] = 0;
	for (isz i=0; i<RET_STACK_SIZE; ++i)
		f->rs[i] = 0;
	f->vn = 0;
	f->rn = 0;
	f->ip = 0;

	store(f, BLK_STATE, 0);
	store(f, BLK_DP, BLK_DICT);
	store(f, BLK_LATEST, 0);

#define X(ID, name, doccomment, set_flags)\
	header(f, name, set_flags);\
	comma(f, OP_##ID);

	INTRINSICS

#undef X

}
void forth_eval(Forth *f, Str line)
{
	f->in = line;
	while (true) 
	{
		Str w = next_word(f);
		if (!w.len) return;
		Cell head = find(f, w);
		bool state = fetch(f, BLK_STATE) != 0;
		Cell num = -1;
		if (head)
		{
			u08 flags = fetch_byte(f, head + WORD_FLAGS);
			bool imm = flags & FLAG_IMM;
			Cell token = token_of(f, head);
			if (state && !imm)
			{
				gen_call(f, token);
			}
			else
			{
				run(f, token);
			}
		}
		else if (number(w, &num))
		{
			if (state)
			{
				gen_lit(f, num);
			}
			else
			{
				push(f, num);
			}
		}
		else
		{
			TRAP();
		}
	}
}

#endif//FORTH_IMPLEMENTATION
