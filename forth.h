#pragma once 
#include "base.h"

typedef struct Forth Forth;
typedef void (*Sink)(void *ctx, Str bytes);

typedef i32 Cell;
typedef u32 UCell;

enum {
    STACK_SIZE = 64
};

enum {
    P_POP,
    P_SHOW,
    P_ADD,
    P_SUB,
    P_MUL,
    P_DIV,
    P_MOD,
    P_DROP,
    P_DUP,
    P_SWAP,
    P_OVER,
    P_ROT,
    P_LROT,

    P_COUNT,
};

static const Str primitive_names[] = {
    [P_POP]  = STR_LIT("."),
    [P_SHOW] = STR_LIT(".s"),
    [P_ADD]  = STR_LIT("+"),
    [P_SUB]  = STR_LIT("-"),
    [P_MUL]  = STR_LIT("*"),
    [P_DIV]  = STR_LIT("/"),
    [P_MOD]  = STR_LIT("mod"),
    [P_DROP] = STR_LIT("drop"),
    [P_DUP]  = STR_LIT("dup"),
    [P_SWAP] = STR_LIT("swap"),
    [P_OVER] = STR_LIT("over"),
    [P_ROT]  = STR_LIT("rot"),
    [P_LROT] = STR_LIT("-rot"),
};

_Static_assert(sizeof(primitive_names)/sizeof(primitive_names[0]) == P_COUNT,
        "primitive_names array is incomplete");

isz primitive_find_index(Str w);

struct Forth {
    Cell stack[STACK_SIZE];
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
    default: TRAP();
    }
}

void forth_eval_word(Forth *f, Str w)
{
    Cell out = 0;
    isz primitive_idx = primitive_find_index(w);
    bool parses_as_number = parse_number(w, &out);
    if (primitive_idx >= 0)
    {
        forth_primitive(f, primitive_idx);
    }
    else if (parses_as_number)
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
