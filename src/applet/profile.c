#include "profile.h"

#include "main.h"
#include "profile/delete.h"
#include "profile/disable.h"
#include "profile/discovery.h"
#include "profile/download.h"
#include "profile/enable.h"
#include "profile/list.h"
#include "profile/nickname.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const struct applet_entry *applets[] = {
    &applet_profile_list,   &applet_profile_enable,   &applet_profile_disable,   &applet_profile_nickname,
    &applet_profile_delete, &applet_profile_download, &applet_profile_discovery, NULL,
};

static int applet_main(const int argc, char **argv) {
    /* No euicc_init here: the leaf subcommand owns initialization, AFTER
     * its argument parsing — so `--help`, usage errors, and unknown
     * subcommands never touch the card (the #478 design). */
    return applet_entry(argc, argv, applets);
}

struct applet_entry applet_profile = {
    .name = "profile",
    .main = applet_main,
};
