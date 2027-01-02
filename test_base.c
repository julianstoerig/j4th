#define BASE_IMPLEMENTATION
#include "base.h"

void check_parse_i64(Str in, bool is_number, i64 wanted, isz rem_len)
{
    i64 x = 0;
    bool r = parse_i64(&in, &x);
    assert(in.len == rem_len);
    assert(is_number == r);
    assert(x == wanted);
}

void check_fmt_i64(i64 in, Str wanted, u08 *buf, isz len)
{
    Str result = fmt_i64(buf, len, in);
    assert(str_eq(result, wanted));
    assert(result.len <= len);
}

void test_parse_i64(void)
{
    check_parse_i64(STR_LIT("42"),                   true,         42,  0);
    check_parse_i64(STR_LIT("-7x"),                  true,         -7,  1);
    check_parse_i64(STR_LIT("+5"),                   true,          5,  0);
    check_parse_i64(STR_LIT(""),                     false,         0,  0);
    check_parse_i64(STR_LIT("-"),                    false,         0,  1);
    check_parse_i64(STR_LIT("x1"),                   false,         0,  2);
    check_parse_i64(STR_LIT("9223372036854775807"),  true,  INT64_MAX,  0);
    check_parse_i64(STR_LIT("9223372036854775808"),  false,         0, 19);
    check_parse_i64(STR_LIT("-9223372036854775808"), true,  INT64_MIN,  0);
}

void test_str_eq(void)
{
    assert( str_eq(STR_LIT("dup"), STR_LIT("dup")));
    assert(!str_eq(STR_LIT("dup"), STR_LIT("du")));
    assert(!str_eq(STR_LIT("du") , STR_LIT("dup")));
    assert(!str_eq(STR_LIT("dup"), STR_LIT("dip")));
    assert( str_eq(STR_LIT(""),    STR_LIT("")));
}

void test_fmt_i64(void)
{
#define BUF_SIZE 255
    u08 buf[BUF_SIZE] = {0};
    check_fmt_i64(0,         STR_LIT("0"),                    buf, BUF_SIZE);
    check_fmt_i64(-1,        STR_LIT("-1"),                   buf, BUF_SIZE);
    check_fmt_i64(11,        STR_LIT("11"),                   buf, BUF_SIZE);
    check_fmt_i64(123,       STR_LIT("123"),                  buf, BUF_SIZE);
    check_fmt_i64(-42,       STR_LIT("-42"),                  buf, BUF_SIZE);
    check_fmt_i64(INT64_MAX, STR_LIT("9223372036854775807"),  buf, BUF_SIZE);
    check_fmt_i64(INT64_MIN, STR_LIT("-9223372036854775808"), buf, BUF_SIZE);
}

void test_is_space(void)
{
	assert( is_space(' '));
	assert( is_space('\t'));
	assert( is_space('\v'));
	assert( is_space('\f'));
	assert( is_space('\n'));
	assert( is_space('\r'));

	assert(!is_space('x'));
	assert(!is_space('!'));
	assert(!is_space('&'));
	assert(!is_space('&'));
}

void test_str_strip(void)
{
	assert(str_eq(STR_LIT("x"), str_strip_left(STR_LIT("x"), is_space)));
	assert(str_eq(STR_LIT("x"), str_strip_left(STR_LIT(" x"), is_space)));
	assert(str_eq(STR_LIT("x "), str_strip_left(STR_LIT(" x "), is_space)));
}

void test_str_take(void)
{
	assert(str_eq(STR_LIT("x"), str_take_left(STR_LIT("x"), is_alpha)));
	assert(str_eq(STR_LIT("x"), str_take_left(STR_LIT("x1"), is_alpha)));
	assert(str_eq(STR_LIT("x123"), str_take_left(STR_LIT("x123 "), is_alnum)));
	assert(str_eq(STR_LIT("x"), str_take_left(STR_LIT("x "), is_space_not)));
}

void test_str_from_cstr(void)
{
	assert(str_eq(STR_LIT(""),        str_from_cstr("")));
	assert(str_eq(STR_LIT("x"),       str_from_cstr("x")));
	assert(str_eq(STR_LIT("test.fs"), str_from_cstr("test.fs")));
	assert(str_eq(STR_LIT(" a b\n"),  str_from_cstr(" a b\n")));
	assert(str_eq(STR_LIT("ab"),      str_from_cstr("ab\0cd")));

	// the result points into the original string, it is not a copy
	const char *cstr = "dup";
	assert(str_from_cstr(cstr).val == (const u08 *)cstr);
}

int main(void)
{
    test_parse_i64();
    test_str_eq();
    test_fmt_i64();
	test_is_space();
	test_str_strip();
	test_str_take();
	test_str_from_cstr();
}
