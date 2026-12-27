#define BASE_IMPLEMENTATION
#include "base.h"
#define FORTH_IMPLEMENTATION
#include "forth.h"
#include <stdio.h>
#include <string.h>

void sink_stdout(void *ctx, Str s) {
    UNUSED(ctx);
    fwrite(s.val, sizeof(s.val[0]), s.len, stdout);
}

int main(void)
{
    Forth f = {0};
    forth_init(&f, NULL, 0, sink_stdout, NULL);

#define BUF_SIZE 4096
    char buf[BUF_SIZE] = {0};
    char *s = 0;
    while ((s = fgets(buf, BUF_SIZE, stdin)))
    {
        isz l = strlen(s);
        Str txt = {.val = (u08*)s, .len = l};
        bool ok = forth_eval(&f, txt);
        if (ok)
        {
            f.sink(f.ctx, STR_LIT(" ok\n"));
        }
    }
}
