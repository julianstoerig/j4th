#include <assert.h>

#define BASE_IMPLEMENTATION
#include "base.h"

void check_parse(Str in, bool is_number, i64 wanted, isz rem_len)
{
    i64 x = 0;
    bool r = parse_i64(&in, &x);
    assert(in.len == rem_len);
    assert(is_number == r);
    assert(x == wanted);
}

void test_parse_i64(void)
{
    check_parse(STR_LIT("42"),  true,   42, 0);
    check_parse(STR_LIT("-7x"), true,   -7, 1);
    check_parse(STR_LIT("+5"),  true,    5, 0);
    check_parse(STR_LIT(""),    false,   0, 0);
    check_parse(STR_LIT("-"),   false,   0, 1);
    check_parse(STR_LIT("x1"),  false,   0, 2);
    check_parse(STR_LIT("9223372036854775807"),  true,  INT64_MAX, 0);
    check_parse(STR_LIT("9223372036854775808"),  false, 0, 19);
    check_parse(STR_LIT("-9223372036854775808"), true,  INT64_MIN, 0);
}


int main(void)
{
    test_parse_i64();
}
