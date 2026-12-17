#include "purge.h"

#include "main.h"
#include <euicc/es10c.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int applet_main(int argc, char **argv) {
    const int ret_init = main_init_euicc();
    if (ret_init != 0)
        return ret_init;

    int ret;

    if (argc < 2) {
        printf("Usage: %s [yes|other]\n", argv[0]);
        printf("\t\tConfirm purge eUICC, all data will lost!\n");
        return -1;
    }

    if (strcmp(argv[1], "yes") != 0) {
        printf("Purge canceled\n");
        return -1;
    }

    if ((ret = es10c_euicc_memory_reset(&euicc_ctx))) {
        const char *reason;
        switch (ret) {
        case 1:
            reason = "nothing to delete";
            break;
        default:
            reason = "unknown";
            break;
        }
        jprint_error("es10c_euicc_memory_reset", reason);
        return -1;
    }

    jprint_success(NULL);

    return 0;
}

struct applet_entry applet_chip_purge = {
    .name = "purge",
    .main = applet_main,
};
