#include <criterion/criterion.h>

#include "at_hex_case.h"

Test(at_hex_case, documented_values) {
    cr_assert_eq(at_hex_case_parse("upper"), AT_HEX_CASE_UPPER);
    cr_assert_eq(at_hex_case_parse("lower"), AT_HEX_CASE_LOWER);
}

Test(at_hex_case, value_is_case_insensitive) {
    cr_assert_eq(at_hex_case_parse("UPPER"), AT_HEX_CASE_UPPER);
    cr_assert_eq(at_hex_case_parse("Upper"), AT_HEX_CASE_UPPER);
    cr_assert_eq(at_hex_case_parse("LOWER"), AT_HEX_CASE_LOWER);
    cr_assert_eq(at_hex_case_parse("loWer"), AT_HEX_CASE_LOWER);
}

Test(at_hex_case, anything_else_is_rejected) {
    cr_assert_eq(at_hex_case_parse("mixed"), -1);
    cr_assert_eq(at_hex_case_parse(""), -1);
    cr_assert_eq(at_hex_case_parse(" upper"), -1);
    cr_assert_eq(at_hex_case_parse(NULL), -1);
}

Test(at_hex_case, default_is_upper) { cr_assert_eq(AT_HEX_CASE_DEFAULT, AT_HEX_CASE_UPPER); }

Test(at_hex_case, name) {
    cr_assert_str_eq(at_hex_case_name(AT_HEX_CASE_UPPER), "upper");
    cr_assert_str_eq(at_hex_case_name(AT_HEX_CASE_LOWER), "lower");
    cr_assert_eq(at_hex_case_name(-1), NULL);
}
