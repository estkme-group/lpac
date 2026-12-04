#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>

#include "euicc/es10b.h"
#include "euicc/hexutil.h"

/* SGP.22 v2.2 5.7.13 (IMEI, Octet8): "the last octet contains the check
 * digit (in high nibble) and an 'F' filler (in low nibble)" — the reverse
 * of the plain TBCD odd-digit fill that gsmbcd2bin emits (F in high
 * nibble). IMEI-only; the ICCID octets stay plain TBCD. */

struct capture {
    uint8_t data[5 + 255];
    uint32_t length;
};

static int capture_transmit(struct euicc_ctx *ctx, uint8_t **rx, uint32_t *rx_len, const uint8_t *tx, uint32_t tx_len) {
    struct capture *capture = ctx->userdata;

    if (tx_len > sizeof(capture->data)) {
        return -1;
    }
    memcpy(capture->data, tx, tx_len);
    capture->length = tx_len;

    /* SW 9000 with no body: the shortest response es10x_command_iter accepts. */
    *rx = malloc(2);
    if (*rx == NULL) {
        return -1;
    }
    (*rx)[0] = 0x90;
    (*rx)[1] = 0x00;
    *rx_len = 2;

    return 0;
}

static const uint8_t *find_bytes(const uint8_t *haystack, size_t haystack_len, const uint8_t *needle,
                                 size_t needle_len) {
    if (needle_len > haystack_len) {
        return NULL;
    }
    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        if (memcmp(haystack + i, needle, needle_len) == 0) {
            return haystack + i;
        }
    }
    return NULL;
}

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
    cr_assert_eq(out[bytes - 1], 0x5F, "the last octet must be check-digit-high / F-low (got 0x%02X)", out[bytes - 1]);
}

Test(hexutil_imei, even_digit_imei_is_plain_tbcd) {
    /* A 14-digit IMEI (no check digit): no fill needed — identical to gsmbcd2bin */
    uint8_t out_tbcd[8] = {0}, out_imei[8] = {0};
    euicc_hexutil_gsmbcd2bin(out_tbcd, sizeof(out_tbcd), "35435111082478", 0);
    const int bytes = euicc_hexutil_imei2bin(out_imei, sizeof(out_imei), "35435111082478");
    cr_assert_eq(bytes, 7);
    cr_assert_eq(memcmp(out_tbcd, out_imei, 7), 0, "an even-digit IMEI has no nibble exception");
}

Test(hexutil_imei, invalid_input_rejected) {
    uint8_t out[8];
    cr_assert_lt(euicc_hexutil_imei2bin(out, sizeof(out), "not-a-imei"), 1);
    cr_assert_lt(euicc_hexutil_imei2bin(out, 0, "354351110824785"), 1);
}

/* The production caller: the IMEI TLV (tag 82, 8 octets) in the AuthenticateServerRequest
 * must carry the imei2bin form. */
Test(hexutil_imei, authenticate_server_request_carries_octet8_exception) {
    static const uint8_t expected_imei_tlv[] = {0x82, 0x08, 0x53, 0x34, 0x15, 0x11, 0x80, 0x42, 0x87, 0x5F};
    /* Minimal DER inputs: only their tags are unpacked, nothing is verified. */
    struct es10b_authenticate_server_param param = {
        .b64_serverSigned1 = "MAOAAao=",
        .b64_serverSignature1 = "XzcBuw==",
        .b64_euiccCiPKIdToBeUsed = "BAHM",
        .b64_serverCertificate = "MAOAAe4=",
    };
    struct es10b_authenticate_server_param_user param_user = {
        .matchingId = NULL,
        .imei = "354351110824785",
    };
    struct euicc_apdu_interface interface = {
        .transmit = capture_transmit,
    };
    struct capture capture = {0};
    struct euicc_ctx ctx = {0};
    uint8_t *transaction_id = NULL;
    uint32_t transaction_id_len = 0;
    char *b64_response = NULL;

    ctx.apdu.interface = &interface;
    ctx.userdata = &capture;
    ctx.es10x_mss = 120;

    const int ret =
        es10b_authenticate_server_r(&ctx, &transaction_id, &transaction_id_len, &b64_response, &param, &param_user);
    cr_assert_eq(ret, 0);
    cr_assert_not_null(find_bytes(capture.data, capture.length, expected_imei_tlv, sizeof(expected_imei_tlv)),
                       "the AuthenticateServerRequest must carry the IMEI with Octet8 = check digit high, F low");

    free(transaction_id);
    free(b64_response);
}
