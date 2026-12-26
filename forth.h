#pragma once 
#include "base.h"

typedef struct Forth Forth;
typedef void (*Sink)(void *ctx, Str bytes);

struct Forth {
    Str  input;
    Sink sink;
    void *ctx;
};

void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx);
bool forth_eval(Forth *f, Str txt);
Str forth_next_word(Forth *f);

#ifdef  FORTH_IMPLEMENTATION
void forth_init(Forth *f, u08 *mem, isz size, Sink sink, void *ctx)
{
    UNUSED(mem);
    UNUSED(size);
    f->input = (Str){0};
    f->sink  = sink;
    f->ctx   = ctx;
}

bool forth_eval(Forth *f, Str txt)
{
    f->input = txt;
    for (Str w = forth_next_word(f); w.len; w = forth_next_word(f))
    {
        f->sink(f->ctx, w);
        f->sink(f->ctx, STR_LIT("\n"));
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
