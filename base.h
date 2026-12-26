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
#endif//BASE_IMPLEMENTATION
