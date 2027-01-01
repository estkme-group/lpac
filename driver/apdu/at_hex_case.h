#pragma once

// Case of the hexadecimal strings the AT drivers put on the wire.
enum at_hex_case {
    AT_HEX_CASE_LOWER = 0,
    AT_HEX_CASE_UPPER = 1,
};

#define AT_HEX_CASE_DEFAULT AT_HEX_CASE_UPPER

// Parses a LPAC_APDU_AT_HEX value ("upper" or "lower", in any case).
// Returns AT_HEX_CASE_*, or -1 when the value is not recognised.
int at_hex_case_parse(const char *value);

const char *at_hex_case_name(int hex_case);
