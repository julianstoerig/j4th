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
#define ISZ_FMT "%td"

typedef bool (*pred_char)(u08);

typedef struct {
	u08 *val;
	isz len;
} Str;

#define STR_LIT(s) ((Str){.val=((u08*)s), .len=sizeof(s)-1})

bool str_eq(Str a, Str b);

#define UNUSED(x) (void)x
#define TRAP()  __builtin_trap()
#define TODO(s) TRAP()
#define assert(c) ((c) ? (void)0 : TRAP())

bool parse_i64(Str *s, i64 *out);
Str fmt_i64(u08 *buf, isz len, i64 x);

bool is_space(u08 c);
bool is_space_not(u08 c);
bool is_lower(u08 c);
bool is_upper(u08 c);
bool is_alpha(u08 c);
bool is_num(u08 c);
bool is_alnum(u08 c);
Str str_strip_left(Str s, pred_char p);
Str str_take_left(Str s, pred_char p);

const char *shift(int *argc, char ***argv);


#ifdef  BASE_IMPLEMENTATION

const char *shift(int *argc, char ***argv)
{
	if (!*argc)
		return NULL;
	const char *arg = **argv;
	*argc -= 1;
	*argv += 1;
	return arg;
}

bool str_eq(Str a, Str b)
{
	if (a.len != b.len) return false;
	for (isz i = 0; i < a.len; ++i)
	{
		if (a.val[i] != b.val[i]) return false;
	}
	return true;
}

// WARN: this function is unfsafe by design
Str str_from_cstr(const char *cstr)
{
	Str s = {0};
	const char *cstr_copy = cstr;
	while (cstr_copy[0])
	{
		++cstr_copy;
		++s.len;
	}
	s.val = (u08*)cstr;
	return s;
}

Str fmt_i64(u08 *buf, isz len, i64 num)
{
	bool neg = num < 0;
	u64 x = num;
	if (neg) x = -x; 
	isz i = 0;
	do
	{
		if (i>=len) TRAP();
		u08 c = (u08)('0' + x % 10);
		buf[i] = c;
		x /= 10;
		++i;
	}
	while (x!=0);

	if (neg)
	{
		if (i>=len) TRAP();
		buf[i] = '-';
		++i;
	}

	for (isz j=0; j<i/2; ++j)
	{
		u08 t        = buf[j];
		buf[j]       = buf[i-1-j];
		buf[i-1-j] = t;
	}
	Str s = {.val=buf, .len=i};
	return s;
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

bool is_space_not(u08 c)
{
	return !is_space(c);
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

Str str_strip_left(Str s, pred_char p)
{
	while (s.len && p(s.val[0]))
	{
		++s.val;
		--s.len;
	}
	return s;
}

Str str_take_left(Str s, pred_char p)
{
	isz i = 0;
	for (; i < s.len && p(s.val[i]); ++i)
		;
	s.len = i;
	return s;
}

#endif//BASE_IMPLEMENTATION
