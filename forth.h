#pragma once 
#include "base.h"

typedef struct Forth Forth;
typedef void (*Sink)(void *ctx, Str bytes);

typedef i32 Cell;
typedef u32 UCell;

enum {
    STACK_SIZE = 64
};

struct Forth {
    Str  input;
    Sink sink;
    Cell stack[STACK_SIZE];
    isz depth;
    void *ctx;
};

void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str txt);
Str forth_next_word(Forth *f);
void forth_push(Forth *f, Cell c);
Cell forth_pop(Forth *f);
bool parse_number(Str word, Cell *out);
void forth_print_number(Forth *f, Cell n);

#ifdef  FORTH_IMPLEMENTATION
void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx)
{
    UNUSED(mem);
    UNUSED(size);
    f->input = (Str){0};
    f->sink  = sink;
    f->depth = 0;
    f->ctx   = ctx;
}

void forth_push(Forth *f, Cell c)
{
    if (f->depth == STACK_SIZE) TRAP();
    f->stack[f->depth++] = c;
}

Cell forth_pop(Forth *f)
{
    if (!f->depth) TRAP();
    return f->stack[--f->depth];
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
    f->input = txt;
    for (Str w = forth_next_word(f); w.len; w = forth_next_word(f))
    {
        Cell out = 0;
        bool parses_as_number = parse_number(w, &out);
        if (str_eq(w, STR_LIT(".")))
        {
            Cell x = forth_pop(f);
            forth_print_number(f, x);
        }
        else if (str_eq(w, STR_LIT("+")))
        {
            UCell top  = forth_pop(f);
            UCell bot  = forth_pop(f);
            UCell ures = bot + top;
            Cell  res  = (Cell)ures; 
            forth_push(f, res);
        }
        else if (str_eq(w, STR_LIT("-")))
        {
            UCell top  = forth_pop(f);
            UCell bot  = forth_pop(f);
            UCell ures = bot - top;
            Cell  res  = (Cell)ures; 
            forth_push(f, res);
        }
        else if (str_eq(w, STR_LIT("*")))
        {
            UCell top  = forth_pop(f);
            UCell bot  = forth_pop(f);
            UCell ures = bot * top;
            Cell  res  = (Cell)ures; 
            forth_push(f, res);
        }
        else if (str_eq(w, STR_LIT("/")))
        {
            Cell top = forth_pop(f);
            Cell bot   = forth_pop(f);
            Cell res = 0;
            if (top == 0)
            {
                TRAP();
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
        }
        else if (str_eq(w, STR_LIT("mod")))
        {
            Cell top = forth_pop(f);
            Cell bot   = forth_pop(f);
            Cell res = 0;
            if (top == 0)
            {
                TRAP();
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
        }
        else if (str_eq(w, STR_LIT("drop")))
        {
            (void)forth_pop(f);
        }
        else if (str_eq(w, STR_LIT("dup")))
        {
            Cell x = forth_pop(f);
            for (isz i=0; i<2; ++i)
                forth_push(f, x);
        }
        else if (str_eq(w, STR_LIT("swap")))
        {
            Cell top = forth_pop(f);
            Cell bot = forth_pop(f);
            forth_push(f, top);
            forth_push(f, bot);
        }
        else if (str_eq(w, STR_LIT("over")))
        {
            Cell top = forth_pop(f);
            Cell bot = forth_pop(f);
            forth_push(f, bot);
            forth_push(f, top);
            forth_push(f, bot);
        }
        else if (str_eq(w, STR_LIT("rot")))
        {
            Cell top = forth_pop(f);
            Cell mid = forth_pop(f);
            Cell bot = forth_pop(f);
            forth_push(f, mid);
            forth_push(f, top);
            forth_push(f, bot);
        }
        else if (str_eq(w, STR_LIT("-rot")))
        {
            Cell top = forth_pop(f);
            Cell mid = forth_pop(f);
            Cell bot = forth_pop(f);
            forth_push(f, top);
            forth_push(f, bot);
            forth_push(f, mid);
        }
        else if (str_eq(w, STR_LIT(".s")))
        {
            for (isz i=0; i<f->depth; ++i)
            {
                Cell x = f->stack[i];
                forth_print_number(f, x);
            }
        }
        else if (parses_as_number)
        {
            forth_push(f, out);
        }
        else
        {
            TRAP();
        }
    }
    return true;
}

Str forth_next_word(Forth *f)
{
    while (f->input.len && is_space(f->input.val[0]))
    {
        ++f->input.val;
        --f->input.len;
    }
    Str w = f->input;
    isz l = 0;
    while (f->input.len && !is_space(f->input.val[0]))
    {
        ++f->input.val;
        --f->input.len;
        ++l;
    }
    w.len = l;
    return w;
}

#endif//FORTH_IMPLEMENTATION
