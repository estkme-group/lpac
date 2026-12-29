#include "process.h"
#include "notification_common.h"

#include <euicc/es10b.h>
#include <euicc/es9p.h>
#include <lpac/utils.h>

#include <errno.h>
#include <main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int _process_single(const uint32_t seqNumber, const bool autoremove) {
    int ret;
    char str_seqNumber[11];
    _cleanup_(es10b_pending_notification_free) struct es10b_pending_notification notification = {0};

    snprintf(str_seqNumber, sizeof(str_seqNumber), "%u", seqNumber);

    jprint_progress("es10b_retrieve_notifications_list", str_seqNumber);
    if (es10b_retrieve_notifications_list(&euicc_ctx, &notification, seqNumber)) {
        jprint_error("es10b_retrieve_notifications_list", NULL);
        return -1;
    }

    euicc_ctx.http.server_address = notification_strstrip(notification.notificationAddress);

    jprint_progress("es9p_handle_notification", str_seqNumber);
    if (es9p_handle_notification(&euicc_ctx, notification.b64_PendingNotification)) {
        jprint_error("es9p_handle_notification", euicc_ctx.http.status.message);
        return -1;
    }

    if (!autoremove) {
        return 0;
    }

    jprint_progress("es10b_remove_notification_from_list", str_seqNumber);
    if ((ret = es10b_remove_notification_from_list(&euicc_ctx, seqNumber))) {
        const char *reason;
        switch (ret) {
        case 1:
            reason = "seqNumber not found";
            break;
        default:
            reason = "unknown";
            break;
        }
        jprint_error("es10b_remove_notification_from_list", reason);
        return -1;
    }

    return 0;
}

static int applet_main(int argc, char **argv) {
    static const char *opt_string = "arh?";

    int fret = 0;
    int all = 0;
    bool autoremove = false;
    int opt = 0;

    while ((opt = getopt(argc, argv, opt_string)) != -1) {
        switch (opt) {
        case 'a':
            all = 1;
            break;
        case 'r':
            autoremove = true;
            break;
        case 'h':
        case '?':
            printf("Usage: %s [OPTIONS] [seqNumber_0] [seqNumber_1]...\n", argv[0]);
            printf("\t -a All notifications\n");
            printf("\t -r Automatically remove processed notifications\n");
            return -1;
        default:
            break;
        }
    }

    if (all) {
        _cleanup_es10b_notification_metadata_list_ struct es10b_notification_metadata_list *notifications = NULL,
                                                                                           *rptr = NULL;

        jprint_progress("es10b_list_notification", NULL);

        const int ret_init = main_init_euicc();
        if (ret_init != 0)
            return ret_init;
        if (es10b_list_notification(&euicc_ctx, &notifications)) {
            jprint_error("es10b_list_notification", NULL);
            return -1;
        }

        rptr = notifications;
        while (rptr) {
            if (_process_single((uint32_t)rptr->seqNumber, autoremove)) {
                fret = -1;
                break;
            }
            rptr = rptr->next;
        }
    } else {
        for (int i = optind; i < argc; i++) {
            unsigned long seqNumber;

            errno = 0;
            char *str_end;
            seqNumber = strtoul(argv[i], &str_end, 10);
            // Although POSIX said user should check errno instead of return value,
            // but errno may not be set when no conversion is performed according to C99.
            // Check nptr is same as str_end to ensure there is no conversion.
            if (argv[i] == str_end || errno != 0) {
                continue;
            }
            if (_process_single((uint32_t)seqNumber, autoremove)) {
                fret = -1;
                break;
            }
        }
    }

    if (fret == 0) {
        jprint_success(NULL);
    }

    return fret;
}

struct applet_entry applet_notification_process = {
    .name = "process",
    .main = applet_main,
};
