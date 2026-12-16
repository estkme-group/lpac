#include "at_cmd.h"

#include <cjson-ext/cJSON_ex.h>
#include <euicc/hexutil.h>
#include <euicc/interface.h>
#include <lpac/utils.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "at_helpers.h"
#include "driver.h"

#define T_CAPS_HEADER_CLA 0x80
#define T_CAPS_HEADER_INS 0xAA
#define T_CAPS_HEADER_P1 0x0
#define T_CAPS_HEADER_P2 0x0
#define T_CAPS_HEADER_CAPS_LEN 0x05

#define T_CAPS_BODY_TAG 0xA9
#define T_CAPS_BODY_LEN 0x03
#define T_CAPS_BODY_CAPS_TAG 0x83
#define T_CAPS_BODY_CAPS_LEN 0x01
#define T_CAPS_BODY_LUID_SUPPORTED 0x01
#define T_CAPS_BODY_LPDP_SUPPORTED (1 << 1)
#define T_CAPS_BODY_LDSD_SUPPORTED (1 << 2)
#define T_CAPS_BODY_CAPS (T_CAPS_BODY_LUID_SUPPORTED | T_CAPS_BODY_LPDP_SUPPORTED | T_CAPS_BODY_LDSD_SUPPORTED)

static int apdu_interface_connect(struct euicc_ctx *ctx) {
    struct at_userdata *userdata = ctx->apdu.interface->userdata;

    const char *device = getenv_or_default(ENV_AT_DEVICE, userdata->default_device);
    if (at_device_open(userdata, device) != 0) {
        fprintf(stderr, "Failed to open device: %s\n", device);
        return -1;
    }

    at_emit_command(userdata, "AT");
    if (at_expect(userdata, NULL, NULL) != 0) {
        fprintf(stderr, "Device not responding to AT commands\n");
        return false;
    }

    at_emit_command(userdata, "AT+CSIM=?");
    if (at_expect(userdata, NULL, NULL) != 0) {
        fprintf(stderr, "Device missing +CSIM support\n");
        return false;
    }

    return true;
}

static void apdu_interface_disconnect(struct euicc_ctx *ctx) {
    struct at_userdata *userdata = ctx->apdu.interface->userdata;
    at_device_close(userdata);
}

static int apdu_interface_transmit(struct euicc_ctx *ctx, uint8_t **rx, uint32_t *rx_len, const uint8_t *tx,
                                   const uint32_t tx_len) {
    struct at_userdata *userdata = ctx->apdu.interface->userdata;

    int fret = 0;
    char *response = NULL;

    char *encoded = NULL;

    *rx = NULL;
    *rx_len = 0;

    encoded = malloc(tx_len * 2 + 1);
    euicc_hexutil_bin2hex(encoded, tx_len * 2 + 1, tx, tx_len);

    at_emit_command(userdata, "AT+CSIM=%u,\"%s\"", tx_len * 2, encoded);
    if (at_expect(userdata, &response, "+CSIM: ") != 0 || response == NULL)
        goto err;

    // Parse the response
    {
        strtok(response, ",");        // Skip the length part
        response = strtok(NULL, ","); // Get the response part
        // unquote strings
        const size_t n = strlen(response);
        if (response[0] == '"' && response[n - 1] == '"') {
            memmove(response, response + 1, n - 2);
            response[n - 2] = '\0'; // Null-terminate the new string
        }
    }

    *rx_len = strlen(response) / 2;
    *rx = malloc(*rx_len);
    if (*rx == NULL)
        goto err;
    int ret = euicc_hexutil_hex2bin_r(*rx, *rx_len, response, strlen(response));
    if (ret < 0)
        goto err;
    *rx_len = ret;

    goto exit;

err:
    fret = -1;
    free(*rx);
    *rx = NULL;
    *rx_len = 0;
exit:
    free(encoded);
    return fret;
}

static int apdu_interface_logic_channel_open(struct euicc_ctx *ctx, const uint8_t *aid, const uint8_t aid_len) {
    _cleanup_free_ char *aid_hex = malloc(aid_len * 2 + 1);
    euicc_hexutil_bin2hex(aid_hex, aid_len * 2 + 1, aid, aid_len);

    // Send MANAGE CHANNEL open
    const uint8_t manage_open[] = {0x00, 0x70, 0x00, 0x00, 0x01};
    _cleanup_free_ uint8_t *resp = NULL;
    uint32_t resp_len = 0;
    uint8_t channel_byte = 0;
    if (apdu_interface_transmit(ctx, &resp, &resp_len, manage_open, sizeof(manage_open)) == 0 && resp_len == 3
        && resp[1] == 0x90 && resp[2] == 0x00) {
        channel_byte = resp[0];
    } else {
        // Some modems reject MANAGE CHANNEL over AT+CSIM. Fall back to the basic channel (0),
        // which may disturb the modem's own USIM session until it re-selects it.
        fprintf(stderr, "WARNING: MANAGE CHANNEL open rejected by modem, falling back to basic channel 0\n");
    }

    /*

        per SGP.22 - RSP Technical Specification v2.6.1; Section 3.4.2 RSP Device Capabilities
            The Device SHALL report its support of LPA functions using the Terminal Capability
            command data defined in ETSI TS 102 221 [6]. This command SHALL be sent before the
            SELECT ISD-R command defined in section 5.7.1.

        per ETSI TS 102 221 V17.1.0 (2022-02); Section 11.1.19 TERMINAL CAPABILITY:
        header:
            CLA: 0x8x (standard logical channels 0-3, Section 10.1.1, table 10.3)
            INS: 0xAA (section 10.1.2 Coding of Instruction Byte)
            P1: 0x00
            P2: 0x00;
            Len: x
        body:
            tag: 0xA9
            len: x
        per ETSI TS 102 221 V17.1.0 (2022-02); Section 11.1.19.2.4 Additional Terminal capability indications related to
       eUICC: Tag: 0x83 Len: 1 caps: per t SGP.22 - RSP Technical Specification v2.6.1; Section 3.4.2 RSP Device
       Capabilities: b1 LPA has LUId support b2 LPA has LPDd support b3 LPA has LDSd support

                For LPAd implementations according to this version of the specification, b1, b2 and b3
                SHALL either all be set to 1 or all be set to 0.

    */

    const uint8_t tcaps[] = {(T_CAPS_HEADER_CLA | channel_byte),
                             T_CAPS_HEADER_INS,
                             T_CAPS_HEADER_P1,
                             T_CAPS_HEADER_P2,
                             T_CAPS_HEADER_CAPS_LEN,
                             T_CAPS_BODY_TAG,
                             T_CAPS_BODY_LEN,
                             T_CAPS_BODY_CAPS_TAG,
                             T_CAPS_BODY_CAPS_LEN,
                             T_CAPS_BODY_CAPS};
    resp = NULL;
    resp_len = 0;
    apdu_interface_transmit(ctx, &resp, &resp_len, tcaps, sizeof(tcaps));

    if (resp_len < 2 || (resp[resp_len - 2] != 0x90)) {
        return -1;
    }

    // Select AID
    _cleanup_free_ uint8_t *select_cmd = malloc(5 + aid_len);
    if (select_cmd == NULL) {
        return -1;
    }
    select_cmd[0] = channel_byte;
    select_cmd[1] = 0xA4;
    select_cmd[2] = 0x04;
    select_cmd[3] = 0x00;
    select_cmd[4] = aid_len;
    memcpy(select_cmd + 5, aid, aid_len);

    resp = NULL;
    resp_len = 0;
    if (apdu_interface_transmit(ctx, &resp, &resp_len, select_cmd, 5 + aid_len) != 0) {
        return -1;
    }

    if (resp_len < 2 || (resp[resp_len - 2] != 0x90 && resp[resp_len - 2] != 0x61)) {
        return -1;
    }
    return (int)channel_byte; // channel number
}

static void apdu_interface_logic_channel_close(struct euicc_ctx *ctx, const uint8_t channel) {
    const uint8_t manage_close[] = {0x00, 0x70, 0x80, channel, 0x00};
    _cleanup_free_ uint8_t *resp = NULL;
    uint32_t resp_len = 0;
    apdu_interface_transmit(ctx, &resp, &resp_len, manage_close, sizeof(manage_close));
}

static int libapduinterface_init(struct euicc_apdu_interface *ifstruct) {
    at_warning_message();

    set_deprecated_env_name(ENV_AT_DEBUG, "AT_DEBUG");
    set_deprecated_env_name(ENV_AT_DEVICE, "AT_DEVICE");

    memset(ifstruct, 0, sizeof(struct euicc_apdu_interface));

    ifstruct->connect = apdu_interface_connect;
    ifstruct->disconnect = apdu_interface_disconnect;
    ifstruct->logic_channel_open = apdu_interface_logic_channel_open;
    ifstruct->logic_channel_close = apdu_interface_logic_channel_close;
    ifstruct->transmit = apdu_interface_transmit;
    ifstruct->userdata = NULL;

    return at_setup_userdata((struct at_userdata **)&ifstruct->userdata);
}

static int libapduinterface_main(const struct euicc_apdu_interface *ifstruct, const int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <list>\n", argv[0]);
        return -1;
    }

    if (strcmp(argv[1], "list") == 0) {
        cJSON *devices = cJSON_CreateArray();
        enumerate_serial_device(devices);
        cJSON *payload = cJSON_CreateObject();
        cJSON_AddStringOrNullToObject(payload, "env", ENV_AT_DEVICE);
        cJSON_AddItemToObject(payload, "data", devices);
        json_print("driver", payload);
    }

    return 0;
}

static void libapduinterface_fini(struct euicc_apdu_interface *ifstruct) {
    struct at_userdata *userdata = ifstruct->userdata;

    at_cleanup_userdata(&userdata);
}

DRIVER_INTERFACE = {
    .type = DRIVER_APDU,
    .name = "at_csim",
    .init = (int (*)(void *))libapduinterface_init,
    .main = (int (*)(void *, int, char **))libapduinterface_main,
    .fini = (void (*)(void *))libapduinterface_fini,
};
