#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "at_helpers.h"
#include "at_hex_case.h"

#include <lpac/utils.h>
#include <unistd.h>

inline void at_warning_message(void) {
    static char *message =
        "WARNING: AT driver is for demo purposes only.\n"
        "WARNING: AT driver strictly complies with \"ETSI TS 127 007\" specification.\n"
        "WARNING: Some operations (e.g: download, delete, etc.), may fail due to insufficient response time.\n";

    if (isatty(fileno(stdin))) {
        fprintf(stderr, "\033[0;31m%s\033[0m", message);
    } else {
        fprintf(stderr, "%s", message);
    }
}

// ETSI TS 127 007 defines the APDU payloads of AT+CSIM/AT+CGLA (and the AID of
// AT+CCHO) as "hexadecimal character format; refer +CSCS", and its "HEX" TE
// character set is defined — and every example given ("00 to FF", "032FE6") —
// with uppercase digits only. Modems that reject one case at all reject the
// lowercase form with a bare ERROR (e.g. Sierra EM7565, Foxconn T99W696,
// Quectel RG502Q-EA); none is known that rejects the uppercase form. The
// uppercase form is therefore the default, and LPAC_APDU_AT_HEX=lower restores
// the lowercase form. See docs/DEVICE-SPECIFIC-CAVEATS.md.
void at_hex_case_resolve(struct at_userdata *userdata) {
    const char *env_value = getenv(ENV_AT_HEX);
    bool from_env = env_value != NULL && env_value[0] != '\0';

    int hex_case = AT_HEX_CASE_DEFAULT;
    if (from_env) {
        hex_case = at_hex_case_parse(env_value);
        if (hex_case < 0) {
            fprintf(stderr, "WARNING: Invalid value '%s' for environment variable '%s', falling back to default\n",
                    env_value, ENV_AT_HEX);
            from_env = false;
            hex_case = AT_HEX_CASE_DEFAULT;
        }
    }
    userdata->hex_case = hex_case;

    if (getenv_or_default(ENV_AT_DEBUG, (bool)false)) {
        char line[64];
        snprintf(line, sizeof(line), "hex payload case: %s (%s)", at_hex_case_name(hex_case),
                 from_env ? ENV_AT_HEX : "default");
        AT_DEBUG("HEX", line);
    }
}

void at_apply_hex_case(struct at_userdata *userdata, char *hex) {
    if (userdata->hex_case != AT_HEX_CASE_UPPER)
        return;

    for (char *p = hex; *p != '\0'; p++)
        *p = (char)toupper((unsigned char)*p);
}

char *at_channel_get(struct at_userdata *userdata, const int index) {
    if (index <= 0 || index > AT_MAX_LOGICAL_CHANNELS)
        return NULL;

    char **channels = userdata->channels;
    return channels[index];
}

int at_channel_set(struct at_userdata *userdata, const int index, const char *identifier) {
    if (index <= 0 || index > AT_MAX_LOGICAL_CHANNELS)
        return -1;

    char **channels = userdata->channels;

    if (channels[index]) {
        free(channels[index]);
    }

    channels[index] = identifier ? strdup(identifier) : NULL;
    return 0;
}

int at_channel_next_id(struct at_userdata *userdata) {
    int index = 1;
    char **channels = userdata->channels;

    while (index <= AT_MAX_LOGICAL_CHANNELS && channels[index] != NULL)
        index++;

    if (index > AT_MAX_LOGICAL_CHANNELS)
        return -1;

    return index;
}

int at_emit_command(struct at_userdata *userdata, const char *fmt, ...) {
    va_list args, args_length;
    va_start(args, fmt);

    va_copy(args_length, args);
    const int n = vsnprintf(NULL, 0, fmt, args_length);
    va_end(args_length);

    _cleanup_free_ char *formatted = calloc(n + 2 /* CR+LF */ + 1, 1);
    if (formatted == NULL) {
        va_end(args);
        return -1;
    }

    vsnprintf(formatted, n + 1, fmt, args);
    va_end(args);

    formatted[n + 0] = '\r'; // CR
    formatted[n + 1] = '\n'; // LF
    formatted[n + 2] = '\0'; // NUL

    AT_DEBUG_TX(formatted);

    int ret = at_write_command(userdata, formatted);
    return ret;
}
