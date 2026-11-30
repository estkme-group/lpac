#include "defaultsmdp.h"

#include <euicc/es10a.h>

#include <main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int applet_main(int argc, char **argv) {
    const char *smdp;

    if (argc < 2) {
        printf("Usage: %s <smdp>\n", argv[0]);
        return -1;
    }

    smdp = argv[1];


    const int ret_init = main_init_euicc();

    if (ret_init != 0)

        return ret_init;

    if (es10a_set_default_dp_address(&euicc_ctx, smdp)) {
        jprint_error("es10a_set_default_dp_address", NULL);
        return -1;
    }

    jprint_success(NULL);

    return 0;
}

struct applet_entry applet_chip_defaultsmdp = {
    .name = "defaultsmdp",
    .main = applet_main,
};
