#pragma once
#include "base.h"

enum {
	VAL_STACK_SIZE = 64,
	RET_STACK_SIZE = 128,
	NAME_LEN_MAX = (1 << 5) - 1,
};

typedef i32 Cell;
typedef u32 uCell;

enum {
	CELL_MIN = INT32_MIN,
	CELL_MAX = INT32_MAX,
};

typedef void (*Sink)(void *ctx, Str s);

typedef struct {
	Str in;
	Str w;
	Sink sink;
	void *ctx;
	u08 *mem;
	Cell vs[VAL_STACK_SIZE];
	Cell rs[RET_STACK_SIZE];
	isz vn;
	isz mark_vn;
	isz rn;
	Cell ip;
	Cell mark_dp;
	Cell mark_latest;
	bool failed;
	bool done;
} Forth;

enum {
	BLK_NONE = 0,
	BLK_STATE = sizeof(Cell),
	BLK_BASE = sizeof(Cell) * 2,
	BLK_DP = sizeof(Cell) * 3,
	BLK_LATEST = sizeof(Cell) * 4,
	BLK_DICT = sizeof(Cell) * 128,
};

enum {
	STATE_EXECUTIING = 0,
	STATE_COMPILING = -1,
};

enum {
	FLAG_NONE  =      0,
	FLAG_IMM   = 1 << 0,
	FLAG_HID   = 1 << 1,
	FLAG_CWORD = 1 << 2, 
};

// MEMORY OFFSETS into a WORD in the BLOCK 
enum {
	WORD_NEXT = 0,
	WORD_FLAGS = sizeof(Cell),
	WORD_NAME_LEN,
	WORD_NAME_VAL,
};

// X(ID, name, doccomment, set_flags)
#define INTRINSICS\
	X(LIT, STR_LIT("(lit)"), "( -- x )", FLAG_CWORD)\
	X(EXIT, STR_LIT("exit"), "( R: addr -- )", FLAG_CWORD)\
	X(DUP, STR_LIT("dup"), "( x -- x x )", FLAG_CWORD)\
	X(DROP, STR_LIT("drop"), "( x -- )", FLAG_CWORD)\
	X(SWAP, STR_LIT("swap"), "( x y -- y x )", FLAG_CWORD)\
	X(ADD, STR_LIT("+"), "( x y -- [x+y] )", FLAG_CWORD)\
	X(SUB, STR_LIT("-"), "( x y -- [x-y] )", FLAG_CWORD)\
	X(MUL, STR_LIT("*"), "( x y -- [x*y] )", FLAG_CWORD)\
	X(DIV, STR_LIT("/"), "( x y -- [x/y] )", FLAG_CWORD)\
	X(GT, STR_LIT(">"), "( x y -- [x>y])", FLAG_CWORD)\
	X(LT, STR_LIT("<"), "( x y -- [x<y])", FLAG_CWORD)\
	X(LEQ, STR_LIT("<="), "( x y -- [x<=y])", FLAG_CWORD)\
	X(GEQ, STR_LIT(">="), "( x y -- [x>=y])", FLAG_CWORD)\
	X(EQ, STR_LIT("="), "( x y -- [x==y])", FLAG_CWORD)\
	X(NEQ, STR_LIT("<>"), "( x y -- [x<>y])", FLAG_CWORD)\
	X(ZERO, STR_LIT("0="), "( x -- [x==0])", FLAG_CWORD)\
	X(NEG, STR_LIT("0<"), "( x -- [x<0])", FLAG_CWORD)\
	X(POS, STR_LIT("0>"), "( x -- [x>0])", FLAG_CWORD)\
	X(AND, STR_LIT("&"), "( x y -- [x&y])", FLAG_CWORD)\
	X(OR, STR_LIT("|"), "( x y -- [x|y])", FLAG_CWORD)\
	X(XOR, STR_LIT("^"), "( x y -- [x&y])", FLAG_CWORD)\
	X(NOT, STR_LIT("~"), "( x -- [~x])", FLAG_CWORD)\
	X(FETCH, STR_LIT("@"), "( addr -- [*add])", FLAG_CWORD)\
	X(STORE, STR_LIT("!"), "( x addr -- )", FLAG_CWORD)\
	X(EMIT, STR_LIT("emit"), "( x -- )", FLAG_CWORD)\
	X(DOT, STR_LIT("."), "(x -- )", FLAG_CWORD)\
	X(DOT_S, STR_LIT(".s"), "( -- )", FLAG_CWORD)\
	X(DEF_BEG, STR_LIT(":"), "( \"name\" -- )", FLAG_CWORD)\
	X(DEF_END, STR_LIT(";"), "( -- )", FLAG_CWORD | FLAG_IMM)\
	X(COM_LINE, STR_LIT("\\"), "( -- )", FLAG_CWORD | FLAG_IMM)\
	X(COM_BLOCK, STR_LIT("("), "( -- )", FLAG_CWORD | FLAG_IMM)\
	X(WORDS, STR_LIT("words"), "( -- )", FLAG_CWORD)\
	X(BYE, STR_LIT("bye"), "( -- )", FLAG_CWORD)\
	X(JEQ, STR_LIT("0branch"), "( x -- )", FLAG_CWORD)\
	X(IF, STR_LIT("if"), "( -- place )", FLAG_CWORD | FLAG_IMM)\
	X(ELSE, STR_LIT("else"), "( place 1 -- place 2 )", FLAG_CWORD | FLAG_IMM)\
	X(THEN, STR_LIT("then"), "( place -- )", FLAG_CWORD | FLAG_IMM)\
	X(BEGIN, STR_LIT("begin"), "( -- target )", FLAG_CWORD | FLAG_IMM)\
	X(UNTIL, STR_LIT("until"), "( target -- )", FLAG_CWORD | FLAG_IMM)\
	X(AGAIN, STR_LIT("again"), "( target -- )", FLAG_CWORD | FLAG_IMM)\
	X(WHILE, STR_LIT("while"), "( target -- place target )", FLAG_CWORD | FLAG_IMM)\
	X(REPEAT, STR_LIT("repeat"), "( place target -- )", FLAG_CWORD | FLAG_IMM)\
	X(RECURSE, STR_LIT("recurse"), "( -- )", FLAG_CWORD | FLAG_IMM)

enum {
#define X(ID, name, doccomment, set_flags)\
	OP_##ID,
	INTRINSICS
#undef X
	OP_COUNT
};

Cell fetch(Forth *f, Cell addr);
void store(Forth *f, Cell addr, Cell x);
u08 fetch_byte(Forth *f, Cell addr);
Str fetch_str(Forth *f, Cell addr, isz len);
void store_byte(Forth *f, Cell addr, u08 x);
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
Cell gen_branch(Forth *f, bool cond);
void gen_resolve(Forth *f, Cell place);
void gen_jump(Forth *f, bool cond, Cell target);

void execute(Forth *f, Cell token);
void run(Forth *f, Cell token);

void forth_init(Forth *f, u08 *mem, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str line);

void fail(Forth *f);

Cell align(Cell addr);

Cell cell_bool(bool x);



#ifdef  FORTH_IMPLEMENTATION

Cell align(Cell addr)
{
	assert(sizeof(Cell) == 4 && "If Cell size changes, this function must be changed to align to that new size.");
	return (addr + 3) & ~0x03;
}

Cell cell_bool(bool x)
{
	return x ? -1 : 0;
}

Cell fetch(Forth *f, Cell addr)
{
	if (addr < 0)
	{
		fail(f);
		return 0;
	}
	Cell x;
	__builtin_memcpy(&x, f->mem + addr, sizeof(Cell));
	return x;
}
void store(Forth *f, Cell addr, Cell x)
{
	if (addr < 0)
	{
		fail(f);
		return ;
	}
	__builtin_memcpy(f->mem + addr, &x, sizeof(Cell));
}
u08 fetch_byte(Forth *f, Cell addr)
{
	if (addr < 0)
	{
		fail(f);
		return 0;
	}
	u08 x = f->mem[addr];
	return x;
}
void store_byte(Forth *f, Cell addr, u08 x)
{
	if (addr < 0)
	{
		fail(f);
		return;
	}
	f->mem[addr] = x;
}
Str fetch_str(Forth *f, Cell addr, isz len)
{
	if (addr < 0)
	{
		fail(f);
		return (Str){0};
	}
	Str s = {0};
	s.len = len;
	s.val = f->mem + addr;
	return s;
}
void push(Forth *f, Cell x)
{
	if (f->vn >= VAL_STACK_SIZE)
	{
		fail(f);
		return;
	}
	f->vs[f->vn++] = x;
}
Cell pop(Forth *f)
{
	if (!f->vn)
	{
		fail(f);
		return 0;
	}
	Cell x = f->vs[--f->vn];
	return x;
}
void rpush(Forth *f, Cell x)
{
	if (f->rn >= RET_STACK_SIZE)
	{
		fail(f);
		return;
	}
	f->rs[f->rn++] = x;
}
Cell rpop(Forth *f)
{
	if (!f->rn)
	{
		fail(f);
		return 0;
	}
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
	if (!name.len || name.len > NAME_LEN_MAX)
	{
		fail(f);
		return;
	}
	Cell dp_old = fetch(f, BLK_DP);
	Cell latest = fetch(f, BLK_LATEST);
	comma(f, latest);
	assert(0 <= flags && flags < 1 << 8);
	comma_byte(f, (u08)flags);
	assert(0 < name.len && name.len <= NAME_LEN_MAX);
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
Cell gen_branch(Forth *f, bool cond)
{
	if (!cond)
		gen_lit(f, 0);
	comma(f, OP_JEQ);
	Cell gap = fetch(f, BLK_DP);
	comma(f, 0);
	return gap;
}
void gen_resolve(Forth *f, Cell place)
{
	store(f, place, fetch(f, BLK_DP));
}
void gen_jump(Forth *f, bool cond, Cell target)
{
}

void execute(Forth *f, Cell token)
{
	// local buffer for printing numbers
#define EXECUTE_BUF_SIZE 32
	u08 buf[EXECUTE_BUF_SIZE] = {0};

	if (token < 0)
		fail(f);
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
		Cell r;
		if (!y)
		{
			fail(f);
			break;
		}
		
		if (y == -1)
		{
			// this is only troublesome on x == CELL_MIN, but
			// since negating is generally faster than dividing,
			// why not do it anyways
			uCell t = (uCell)x;
			t = -t;
			r = (Cell)t;
		}
		else
		{
			r = x / y;
		}
		push(f, r);
	} break;
	case OP_GT:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x > y);
		push(f, r);
	} break;
	case OP_LT:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x < y);
		push(f, r);
	} break;
	case OP_GEQ:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x >= y);
		push(f, r);
	} break;
	case OP_LEQ:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x <= y);
		push(f, r);
	} break;
	case OP_EQ:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x == y);
		push(f, r);
	} break;
	case OP_NEQ:
	{
		Cell y = pop(f);
		Cell x = pop(f);
		Cell r = cell_bool(x != y);
		push(f, r);
	} break;
	case OP_ZERO:
	{
		Cell x = pop(f);
		Cell r = cell_bool(x == 0);
		push(f, r);
	} break;
	case OP_NEG:
	{
		Cell x = pop(f);
		Cell r = cell_bool(x < 0);
		push(f, r);
	} break;
	case OP_POS:
	{
		Cell x = pop(f);
		Cell r = cell_bool(x > 0);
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
		if (addr < 0)
			fail(f);
		Cell r = fetch(f, addr);
		push(f, r);
	} break;
	case OP_STORE:
	{
		Cell addr = pop(f);
		Cell x = pop(f);
		if (f->failed)
			break;
		store(f, addr, x);
	} break;
	case OP_EMIT:
	{
		Cell x = pop(f);
		u08 c = (u08)x;
		Str w = {.val=&c, .len=1};
		if (f->failed)
			break;
		f->sink(f->ctx, w);
	} break;
	case OP_DOT:
	{
		Cell x = pop(f);
		Str w = fmt_i64(buf, EXECUTE_BUF_SIZE, (i64)x);
		if (f->failed)
			break;
		f->sink(f->ctx, w);
		f->sink(f->ctx, STR_LIT(" "));
	} break;
	case OP_DOT_S:
	{
		f->sink(f->ctx, STR_LIT("<"));
		Str w = fmt_i64(buf, EXECUTE_BUF_SIZE, (i64)f->vn);
		f->sink(f->ctx, w);
		f->sink(f->ctx, STR_LIT("> "));
		for (isz i = 0; i < f->vn; ++i)
		{
			w = fmt_i64(buf, EXECUTE_BUF_SIZE, (i64)f->vs[i]);
			f->sink(f->ctx, w);
			f->sink(f->ctx, STR_LIT(" "));
		}
	} break;
	case OP_DEF_BEG:
	{
		f->mark_dp = fetch(f, BLK_DP);
		f->mark_latest = fetch(f, BLK_LATEST);
		f->mark_vn = f->vn;

		Str name = next_word(f);
		header(f, name, FLAG_HID);
		store(f, BLK_STATE, STATE_COMPILING);
	} break;
	case OP_DEF_END:
	{
		if (f->vn != f->mark_vn)
		{
			fail(f);
			break;
		}
		gen_exit(f);
		u08 flags = fetch_byte(f, fetch(f, BLK_LATEST) + WORD_FLAGS);
		flags &= ~FLAG_HID;
		store_byte(f, fetch(f, BLK_LATEST) + WORD_FLAGS, flags);
		store(f, BLK_STATE, STATE_EXECUTIING);
	} break;
	case OP_COM_LINE:
	{
		f->in.len = 0;
	} break;
	case OP_COM_BLOCK:
	{
		while (f->in.len)
		{
			u08 c = f->in.val[0];
			++f->in.val;
			--f->in.len;
			if (c == ')')
				break;
		}
	} break;
	case OP_WORDS:
	{
		Cell cur = fetch(f, BLK_LATEST);
		while (cur)
		{
			bool hidden = fetch_byte(f, cur + WORD_FLAGS) & FLAG_HID;
			if (!hidden)
			{
				u08 len = fetch_byte(f, cur + WORD_NAME_LEN);
				Str name = fetch_str(f, cur + WORD_NAME_VAL, len);
				f->sink(f->ctx, name);
				f->sink(f->ctx, STR_LIT(" "));
			}
			cur = fetch(f, cur);
		}
	} break;
	case OP_BYE:
	{
		f->done = true;
	} break;
	case OP_JEQ:
	{
		Cell dest = fetch(f, f->ip);
		f->ip += sizeof(Cell);
		Cell x = pop(f);
		if (!x)
			f->ip = dest;
	} break;
	case OP_IF:
	{
		Cell addr = gen_branch(f, true);
		push(f, addr);
	} break;
	case OP_ELSE:
	{
		Cell gap = pop(f);
		Cell addr = gen_branch(f, false);
		push(f, addr);
		gen_resolve(f, gap);
	} break;
	case OP_THEN:
	{
		Cell addr = pop(f);
		gen_resolve(f, addr);
	} break;
	default:
	{
		if (token < OP_COUNT)
		{
			fail(f);
			break;
		}
		rpush(f, f->ip);
		f->ip = token;
	} break;
	}
}
void run(Forth *f, Cell token)
{
	Cell ip = f->ip;
	f->ip = 0;
	execute(f, token);
	while (f->ip && !f->done)
	{
		Cell token = fetch(f, f->ip);
		if (f->failed) break;
		f->ip += sizeof(Cell);
		execute(f, token);
		if (f->failed) break;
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

	f->failed = false;
	f->done = false;

	store(f, BLK_STATE, STATE_EXECUTIING);
	store(f, BLK_DP, BLK_DICT);
	store(f, BLK_LATEST, 0);

#define X(ID, name, doccomment, set_flags)\
	header(f, name, set_flags);\
	comma(f, OP_##ID);

	INTRINSICS

#undef X

}
bool forth_eval(Forth *f, Str line)
{
	f->in = line;
	while (!f->done) 
	{
		Str w = next_word(f);
		f->w = w;
		if (!w.len) return true;
		Cell head = find(f, w);
		Cell state = fetch(f, BLK_STATE);
		Cell num = -1;
		if (head)
		{
			u08 flags = fetch_byte(f, head + WORD_FLAGS);
			bool imm = flags & FLAG_IMM;
			Cell token = token_of(f, head);
			if (state == STATE_COMPILING && !imm)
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
			if (state == STATE_EXECUTIING)
			{
				push(f, num);
			}
			else
			{
				gen_lit(f, num);
			}
		}
		else
		{
			fail(f);
		}
		if (f->failed)
		{
			f->sink(f->ctx, STR_LIT("\nERROR at "));
			f->sink(f->ctx, f->w);
			f->sink(f->ctx, STR_LIT("\n"));
			f->vn = 0;
			f->rn = 0;
			f->ip = 0;
			f->failed = false;

			if (fetch_byte(f, fetch(f, BLK_LATEST) + WORD_FLAGS) & FLAG_HID)
			{
				store(f, BLK_DP, f->mark_dp);
				store(f, BLK_LATEST, f->mark_latest);
			}
			store(f, BLK_STATE, STATE_EXECUTIING);

			return false;
		}
	}
	return true;
}

void fail(Forth *f)
{
	f->failed = true;
}

#endif//FORTH_IMPLEMENTATION
