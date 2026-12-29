#include "enable.h"

#include "main.h"
#include <lpac/utils.h>

#include <euicc/es10c.h>

#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>

static int applet_main(int argc, char **argv) {
    int ret;
    const char *param;
    bool refreshflag = false;

    // getopt: a true commandline parser — --help and parse errors never
    // reach the card (the #478 design)
    static const char *opt_string = "h";
    int opt;
    while ((opt = getopt(argc, argv, opt_string)) != -1) {
        switch (opt) {
        case 'h':
            printf("Usage: %s [iccid/aid] [refreshflag]\n", argv[0]);
            printf("\t[refreshflag]: optional\n");
            return 0;
        default:
            return -1;
        }
    }
    if (optind >= argc) {
        printf("Usage: %s [iccid/aid] [refreshflag]\n", argv[0]);
        printf("\t[refreshflag]: optional\n");
        return -1;
    }
    param = argv[optind];
    if (optind + 1 < argc)
        refreshflag = str_to_bool(argv[optind + 1]) == true;

    const int ret_init = main_init_euicc();
    if (ret_init != 0)
        return ret_init;

    ret = es10c_enable_profile(&euicc_ctx, param, refreshflag);

    if (ret) {
        const char *reason;
        switch (ret) {
        case 1:
            reason = "iccid or aid not found";
            break;
        case 2:
            reason = "profile not in disabled state";
            break;
        case 3:
            reason = "disallowed by policy";
            break;
        case 4:
            reason = "wrong profile reenabling";
            break;
        case -1:
            reason = "internal error, maybe illegal iccid/aid coding";
            break;
        default:
            reason = "unknown";
            break;
        }
        jprint_error("es10c_enable_profile", reason);
        return -1;
    }

    jprint_success(NULL);

    return 0;
}

struct applet_entry applet_profile_enable = {
    .name = "enable",
    .main = applet_main,
};
