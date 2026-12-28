#pragma once 
#include "base.h"

typedef struct Forth Forth;
typedef void (*Sink)(void *ctx, Str bytes);

typedef i32 Cell;
typedef u32 UCell;

enum {
    STACK_SIZE = 64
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

struct Forth {
    Cell stack[STACK_SIZE];
    Cell got[STACK_SIZE];
    isz got_depth;
    Str s; // remaining program
    Str e; // string representation of the current error, if any
    Sink sink;
    isz depth;
    void *ctx;
};

void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str txt);
void forth_eval_word(Forth *f, Str w);
Str forth_next_word(Forth *f);
void forth_push(Forth *f, Cell c);
Cell forth_pop(Forth *f);
void forth_fail(Forth *f, Str msg);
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

void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx)
{
    UNUSED(mem);
    UNUSED(size);
    f->s = (Str){0};
    f->e = (Str){0};
    f->sink  = sink;
    f->depth = 0;
    f->ctx   = ctx;
}

void forth_push(Forth *f, Cell c)
{
    if (f->depth == STACK_SIZE)
    {
        forth_fail(f, STR_LIT("stack overflow"));
        return;
    }
    f->stack[f->depth++] = c;
}

Cell forth_pop(Forth *f)
{
    if (!f->depth)
    {
        forth_fail(f, STR_LIT("stack underflow"));
        return 0;
    }
    return f->stack[--f->depth];
}

void forth_fail(Forth *f, Str msg)
{
    if (f->e.len) return;
    f->e = msg;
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
    for (Str w = forth_next_word(f); w.len; w = forth_next_word(f))
    {
        forth_eval_word(f, w);
        if (f->e.len)
        {
            f->sink(f->ctx, w);
            f->sink(f->ctx, STR_LIT(" ? "));
            f->sink(f->ctx, f->e);
            f->sink(f->ctx, STR_LIT("\n"));
            f->e = (Str){0};
            f->depth = 0;
            return false;
        }
    }
    return true;
}

Cell c_to_forth_bool(bool b)
{
    return b ? -1 : 0;
}

bool stacks_equal(Cell *a, isz a_n, Cell *b, isz b_n)
{
    if (a_n != b_n)
        return false;
    for (isz i=0; i<a_n; ++i)
        if (a[i] != b[i])
            return false;
    return true;
}

void forth_primitive(Forth *f, isz p)
{
    switch (p)
    {
    case P_POP:
    {
        Cell x = forth_pop(f);
        if (!f->e.len)
        {
            forth_print_number(f, x);
        }
        break;
    }
    case P_ADD:
    {
        UCell top  = forth_pop(f);
        UCell bot  = forth_pop(f);
        UCell ures = bot + top;
        Cell  res  = (Cell)ures; 
        forth_push(f, res);
        break;
    }
    case P_SUB:
    {
        UCell top  = forth_pop(f);
        UCell bot  = forth_pop(f);
        UCell ures = bot - top;
        Cell  res  = (Cell)ures; 
        forth_push(f, res);
        break;
    }
    case P_MUL:
    {
        UCell top  = forth_pop(f);
        UCell bot  = forth_pop(f);
        UCell ures = bot * top;
        Cell  res  = (Cell)ures; 
        forth_push(f, res);
        break;
    }
    case P_DIV:
    {
        Cell top = forth_pop(f);
        Cell bot   = forth_pop(f);
        Cell res = 0;
        if (top == 0)
        {
            forth_fail(f, STR_LIT("division by zero"));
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
        forth_push(f, res);
        break;
    }
    case P_MOD:
    {
        Cell top = forth_pop(f);
        Cell bot   = forth_pop(f);
        Cell res = 0;
        if (top == 0)
        {
            forth_fail(f, STR_LIT("division by zero"));
        }
        else if (top == -1)
        {
            res = 0;
        }
        else
        {
            res = bot % top;
        }
        forth_push(f, res);
        break;
    }
    case P_DROP:
    {
        (void)forth_pop(f);
        break;
    }
    case P_DUP:
    {
        Cell x = forth_pop(f);
        for (isz i=0; i<2; ++i)
            forth_push(f, x);
        break;
    }
    case P_SWAP:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        forth_push(f, top);
        forth_push(f, bot);
        break;
    }
    case P_OVER:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        forth_push(f, bot);
        forth_push(f, top);
        forth_push(f, bot);
        break;
    }
    case P_ROT:
    {
        Cell top = forth_pop(f);
        Cell mid = forth_pop(f);
        Cell bot = forth_pop(f);
        forth_push(f, mid);
        forth_push(f, top);
        forth_push(f, bot);
        break;
    }
    case P_LROT:
    {
        Cell top = forth_pop(f);
        Cell mid = forth_pop(f);
        Cell bot = forth_pop(f);
        forth_push(f, top);
        forth_push(f, bot);
        forth_push(f, mid);
        break;
    }
    case P_SHOW:
    {
        for (isz i=0; i<f->depth; ++i)
        {
            Cell x = f->stack[i];
            forth_print_number(f, x);
        }
        break;
    }
    case P_EQ:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot == top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_NEQ:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot != top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_LT:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot < top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_GT:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot > top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_LEQ:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot <= top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_GEQ:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        bool res = bot >= top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_ZERO:
    {
        Cell top = forth_pop(f);
        bool res = 0 == top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_NEG:
    {
        Cell top = forth_pop(f);
        bool res = 0 > top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_POS:
    {
        Cell top = forth_pop(f);
        bool res = 0 < top;
        forth_push(f, c_to_forth_bool(res));
        break;
    }
    case P_AND:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        Cell res = top & bot;
        forth_push(f, res);
        break;
    }
    case P_OR:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        Cell res = top | bot;
        forth_push(f, res);
        break;
    }
    case P_XOR:
    {
        Cell top = forth_pop(f);
        Cell bot = forth_pop(f);
        Cell res = top ^ bot;
        forth_push(f, res);
        break;
    }
    case P_INVERT:
    {
        Cell top = forth_pop(f);
        Cell res = ~top;
        forth_push(f, res);
        break;
    }
    case P_LSHIFT:
    {
        UCell top = forth_pop(f);
        UCell bot = forth_pop(f);
        Cell res = top < 32 ? bot << top : 0;
        forth_push(f, res);
        break;
    }
    case P_RSHIFT:
    {
        UCell top = forth_pop(f);
        UCell bot = forth_pop(f);
        Cell res = top < 32 ? bot >> top : 0;
        forth_push(f, res);
        break;
    }
    case P_TEST_OPEN:
    {
        f->got_depth = 0;
        f->depth     = 0;
        break;
    }
    case P_TEST_ARROW:
    {
        for (isz i=0; i<f->depth; ++i)
        {
            f->got[i] = f->stack[i];
        }
        f->got_depth = f->depth;
        f->depth     = 0;
        break;
    }
    case P_TEST_CLOSE:
    {
        if (stacks_equal(f->stack, f->depth, f->got, f->got_depth))
        {
            f->depth = 0;
        }
        else
        {
            f->sink(f->ctx, STR_LIT("expected:\n"));
            for (isz i=0; i<f->depth; ++i)
                forth_print_number(f, f->stack[i]);
            f->sink(f->ctx, STR_LIT("\ngot:\n"));
            for (isz i=0; i<f->got_depth; ++i)
                forth_print_number(f, f->got[i]);
            f->sink(f->ctx, STR_LIT("\n"));
            forth_fail(f, STR_LIT("wrong result"));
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
        forth_push(f, out);
    }
    else
    {
        forth_fail(f, STR_LIT("unknown word"));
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
