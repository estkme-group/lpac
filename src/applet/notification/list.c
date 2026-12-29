#include "list.h"

#include "main.h"
#include "notification_common.h"

#include <euicc/es10b.h>
#include <euicc/tostr.h>
#include <lpac/utils.h>

#include <getopt.h>
#include <stdio.h>
#include <unistd.h>

static int applet_main(int argc, char **argv) {
    _cleanup_es10b_notification_metadata_list_ struct es10b_notification_metadata_list *notifications = NULL,
                                                                                       *rptr = NULL;
    cJSON *jdata = NULL;

    static const char *opt_string = "h";
    int opt;
    while ((opt = getopt(argc, argv, opt_string)) != -1) {
        switch (opt) {
        case 'h':
            printf("Usage: %s\n", argv[0]);
            return 0;
        default:
            return -1;
        }
    }

    const int ret_init = main_init_euicc();
    if (ret_init != 0)
        return ret_init;
    if (es10b_list_notification(&euicc_ctx, &notifications)) {
        jprint_error("es10b_list_notification", NULL);
        return -1;
    }

    jdata = cJSON_CreateArray();
    rptr = notifications;
    while (rptr) {
        cJSON *jnotification = NULL;

        jnotification = cJSON_CreateObject();
        cJSON_AddNumberToObject(jnotification, "seqNumber", (uint32_t)rptr->seqNumber);
        cJSON_AddStringOrNullToObject(jnotification, "profileManagementOperation",
                                      euicc_profilemanagementoperation2str(rptr->profileManagementOperation));
        cJSON_AddStringOrNullToObject(jnotification, "notificationAddress",
                                      notification_strstrip(rptr->notificationAddress));
        cJSON_AddStringOrNullToObject(jnotification, "iccid", rptr->iccid);
        cJSON_AddItemToArray(jdata, jnotification);

        rptr = rptr->next;
    }

    jprint_success(jdata);

    return 0;
}

struct applet_entry applet_notification_list = {
    .name = "list",
    .main = applet_main,
};
