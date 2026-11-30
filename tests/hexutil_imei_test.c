#include <criterion/criterion.h>
#include <string.h>

#include "euicc/hexutil.h"

/* SGP.22 v2.2 5.7.13 (IMEI, Octet8): "the last octet contains the check
 * digit (in high nibble) and an 'F' filler (in low nibble)" — the reverse
 * of the plain TBCD odd-digit fill that gsmbcd2bin emits (F in high
 * nibble). IMEI-only; the ICCID octets stay plain TBCD. */

Test(hexutil_imei, last_octet_carries_check_digit_high) {
    /* 15-digit IMEI: the odd count would fill TBCD as ...digit F; the
     * Octet8 exception must flip it to ...F digit-low... i.e. check digit
     * high, F filler low. */
    uint8_t out[8] = {0};
    const int bytes = euicc_hexutil_imei2bin(out, sizeof(out), "354351110824785");
    cr_assert_eq(bytes, 8, "a 15-digit IMEI encodes to 8 octets");
    /* the 15th digit '5' is the check digit: plain TBCD fills the odd
     * position as 0xF5 (F high, 5 low); the Octet8 exception flips it to
     * 0x5F (check digit HIGH, F filler LOW) per SGP.22 5.7.13 */
    cr_assert_eq(out[bytes - 1], 0x5F,
        "the last octet must be check-digit-high / F-low (got 0x%02X)", out[bytes - 1]);
}

Test(hexutil_imei, even_digit_imei_is_plain_tbcd) {
    /* A 14-digit IMEI (no check digit): no fill needed — identical to gsmbcd2bin */
    uint8_t out_tbcd[8] = {0}, out_imei[8] = {0};
    euicc_hexutil_gsmbcd2bin(out_tbcd, sizeof(out_tbcd), "35435111082478", 0);
    const int bytes = euicc_hexutil_imei2bin(out_imei, sizeof(out_imei), "35435111082478");
    cr_assert_eq(bytes, 7);
    cr_assert_eq(memcmp(out_tbcd, out_imei, 7), 0,
        "an even-digit IMEI has no nibble exception");
}

Test(hexutil_imei, invalid_input_rejected) {
    uint8_t out[8];
    cr_assert_lt(euicc_hexutil_imei2bin(out, sizeof(out), "not-a-imei"), 1);
    cr_assert_lt(euicc_hexutil_imei2bin(out, 0, "354351110824785"), 1);
}
