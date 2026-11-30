#include "nickname.h"
#include "main.h"

#include <euicc/es10c.h>

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int applet_main(int argc, char **argv) {
    int ret;
    const char *iccid;
    const char *new_name;

    static const char *opt_string = "h";
    int opt;
    while ((opt = getopt(argc, argv, opt_string)) != -1) {
        switch (opt) {
        case 'h':
            printf("Usage: %s [iccid] [new_name]\n", argv[0]);
            printf("\t[new_name]: optional\n");
            return 0;
        default:
            return -1;
        }
    }
    if (optind >= argc) {
        printf("Usage: %s [iccid] [new_name]\n", argv[0]);
        printf("\t[new_name]: optional\n");
        return -1;
    }

    iccid = argv[optind];
    if (optind + 1 < argc) {
        new_name = argv[optind + 1];
    } else {
        new_name = "";
    }

    const int ret_init = main_init_euicc();
    if (ret_init != 0)
        return ret_init;

    if ((ret = es10c_set_nickname(&euicc_ctx, iccid, new_name))) {
        const char *reason;
        switch (ret) {
        case 1:
            reason = "iccid not found";
            break;
        default:
            reason = "unknown";
            break;
        }
        jprint_error("es10c_set_nickname", reason);
        return -1;
    }

    jprint_success(NULL);

    return 0;
}

struct applet_entry applet_profile_nickname = {
    .name = "nickname",
    .main = applet_main,
};
