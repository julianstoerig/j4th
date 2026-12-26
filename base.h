#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t  u08;
typedef uint32_t u32;
typedef uint64_t u64;
typedef  int32_t i32;
typedef  int64_t i64;

typedef ptrdiff_t isz;

typedef struct {
    u08 *val;
    isz len;
} Str;

#define STR_LIT(s) ((Str){.val=((u08*)s), .len=sizeof(s)-1})

#define UNUSED(x) (void)x
#define TODO(s) __builtin_trap()

bool is_space(u08 c);
bool is_lower(u08 c);
bool is_upper(u08 c);
bool is_alpha(u08 c);
bool is_num(u08 c);
bool is_alnum(u08 c);

bool parse_i64(Str *s, i64 *out);

#ifdef  BASE_IMPLEMENTATION
bool is_space(u08 c)
{
    switch (c)
    {
    case ' ':
    case '\t':
    case '\v':
    case '\f':
    case '\n':
    case '\r':
        return true;
    default:
        return false;
    }
}

bool is_lower(u08 c)
{
    return 'a' <= c && c <= 'z';
}

bool is_upper(u08 c)
{
    return 'A' <= c && c <= 'Z';
}

bool is_alpha(u08 c)
{
    return is_lower(c) || is_upper(c);
}

bool is_num(u08 c)
{
    return '0' <= c && c <= '9';
}

bool is_alnum(u08 c)
{
    return is_alpha(c) || is_num(c);
}

bool parse_i64(Str *s, i64 *out)
{
    Str r = *s;
    bool neg = false;
    bool found_number = false; 
    if (r.len && (r.val[0] == '+' || r.val[0] == '-'))
    {
        neg = r.val[0] == '-';
        ++r.val;
        --r.len;
    }
    u64 x = 0;
    while (r.len && is_num(r.val[0]))
    {
        u64 d = r.val[0] - '0';

        u64 limit = neg ? (u64)INT64_MAX+1 : (u64)INT64_MAX;
        if (x > (limit-d) / 10) return false;

        x = 10*x + d;

        found_number = true;
        ++r.val;
        --r.len;
    }
    if (found_number)
    {
        *out = neg ? -x : x;
        *s = r;
        return true;
    }
    else
    {
        return false;
    }
}



#endif//BASE_IMPLEMENTATION
