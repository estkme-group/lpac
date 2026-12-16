#include "at_hex_case.h"

#include <stddef.h>
#include <strings.h>

int at_hex_case_parse(const char *value) {
    if (value == NULL)
        return -1;
    if (strcasecmp(value, "upper") == 0)
        return AT_HEX_CASE_UPPER;
    if (strcasecmp(value, "lower") == 0)
        return AT_HEX_CASE_LOWER;
    return -1;
}

const char *at_hex_case_name(int hex_case) {
    switch (hex_case) {
    case AT_HEX_CASE_LOWER:
        return "lower";
    case AT_HEX_CASE_UPPER:
        return "upper";
    default:
        return NULL;
    }
}
