#include "info.h"

#include "main.h"
#include <cjson/cJSON.h>
#include <euicc/es10a.h>
#include <euicc/es10c.h>
#include <euicc/es10c_ex.h>
#include <lpac/utils.h>

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int applet_main(int argc, char **argv) {
    _cleanup_free_ char *eid = NULL;
    _cleanup_(es10a_euicc_configured_addresses_free) struct es10a_euicc_configured_addresses addresses = {0};
    _cleanup_es10b_rat_list_ struct es10b_rat *ratList = NULL;
    _cleanup_(es10c_ex_euiccinfo2_free) struct es10c_ex_euiccinfo2 euiccinfo2 = {0};
    cJSON *jaddresses = NULL, *jratList = NULL, *jeuiccinfo2 = NULL, *jdata = NULL;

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
    if (es10c_get_eid(&euicc_ctx, &eid)) {
        jprint_error("es10c_get_eid", NULL);
        return -1;
    }

    if (es10a_get_euicc_configured_addresses(&euicc_ctx, &addresses) == 0) {
        jaddresses = cJSON_CreateObject();
    }

    if (es10b_get_rat(&euicc_ctx, &ratList) == 0) {
        jratList = cJSON_CreateArray();
    }

    if (es10c_ex_get_euiccinfo2(&euicc_ctx, &euiccinfo2) == 0) {
        jeuiccinfo2 = cJSON_CreateObject();
    }

    jdata = cJSON_CreateObject();
    cJSON_AddStringOrNullToObject(jdata, "eidValue", eid);

    if (jaddresses) {
        cJSON_AddStringOrNullToObject(jaddresses, "defaultDpAddress", addresses.defaultDpAddress);
        cJSON_AddStringOrNullToObject(jaddresses, "rootDsAddress", addresses.rootDsAddress);
    }
    cJSON_AddItemToObject(jdata, "EuiccConfiguredAddresses", jaddresses);

    if (jeuiccinfo2) {
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "profileVersion", euiccinfo2.profileVersion);
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "svn", euiccinfo2.svn);
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "euiccFirmwareVer", euiccinfo2.euiccFirmwareVer);
        {
            cJSON *jextCardResource = cJSON_CreateObject();

            cJSON_AddNumberToObject(jextCardResource, "installedApplication",
                                    euiccinfo2.extCardResource.installedApplication);
            cJSON_AddNumberToObject(jextCardResource, "freeNonVolatileMemory",
                                    euiccinfo2.extCardResource.freeNonVolatileMemory);
            cJSON_AddNumberToObject(jextCardResource, "freeVolatileMemory",
                                    euiccinfo2.extCardResource.freeVolatileMemory);

            cJSON_AddItemToObject(jeuiccinfo2, "extCardResource", jextCardResource);
        }
        if (euiccinfo2.uiccCapability) {
            cJSON *juiccCapability = cJSON_CreateArray();
            for (int i = 0; euiccinfo2.uiccCapability[i] != NULL; i++) {
                cJSON_AddItemToArray(juiccCapability, cJSON_CreateString(euiccinfo2.uiccCapability[i]));
            }
            cJSON_AddItemToObject(jeuiccinfo2, "uiccCapability", juiccCapability);
        }
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "ts102241Version", euiccinfo2.ts102241Version);
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "globalplatformVersion", euiccinfo2.globalplatformVersion);
        if (euiccinfo2.rspCapability) {
            cJSON *jrspCapability = cJSON_CreateArray();
            for (int i = 0; euiccinfo2.rspCapability[i] != NULL; i++) {
                cJSON_AddItemToArray(jrspCapability, cJSON_CreateString(euiccinfo2.rspCapability[i]));
            }
            cJSON_AddItemToObject(jeuiccinfo2, "rspCapability", jrspCapability);
        }
        if (euiccinfo2.euiccCiPKIdListForVerification) {
            cJSON *verification_keys = cJSON_CreateArray();
            for (int i = 0; euiccinfo2.euiccCiPKIdListForVerification[i] != NULL; i++) {
                cJSON_AddItemToArray(verification_keys,
                                     cJSON_CreateString(euiccinfo2.euiccCiPKIdListForVerification[i]));
            }
            cJSON_AddItemToObject(jeuiccinfo2, "euiccCiPKIdListForVerification", verification_keys);
        }
        if (euiccinfo2.euiccCiPKIdListForSigning) {
            cJSON *signing_keys = cJSON_CreateArray();
            for (int i = 0; euiccinfo2.euiccCiPKIdListForSigning[i] != NULL; i++) {
                cJSON_AddItemToArray(signing_keys, cJSON_CreateString(euiccinfo2.euiccCiPKIdListForSigning[i]));
            }
            cJSON_AddItemToObject(jeuiccinfo2, "euiccCiPKIdListForSigning", signing_keys);
        }
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "euiccCategory", euiccinfo2.euiccCategory);
        if (euiccinfo2.forbiddenProfilePolicyRules) {
            cJSON *jforbiddenProfilePolicyRules = cJSON_CreateArray();
            for (int i = 0; euiccinfo2.forbiddenProfilePolicyRules[i] != NULL; i++) {
                cJSON_AddItemToArray(jforbiddenProfilePolicyRules,
                                     cJSON_CreateString(euiccinfo2.forbiddenProfilePolicyRules[i]));
            }
            cJSON_AddItemToObject(jeuiccinfo2, "forbiddenProfilePolicyRules", jforbiddenProfilePolicyRules);
        }
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "ppVersion", euiccinfo2.ppVersion);
        cJSON_AddStringOrNullToObject(jeuiccinfo2, "sasAcreditationNumber", euiccinfo2.sasAcreditationNumber);
        {
            cJSON *jcertificationDataObject = cJSON_CreateObject();

            cJSON_AddStringOrNullToObject(jcertificationDataObject, "platformLabel",
                                          euiccinfo2.certificationDataObject.platformLabel);
            cJSON_AddStringOrNullToObject(jcertificationDataObject, "discoveryBaseURL",
                                          euiccinfo2.certificationDataObject.discoveryBaseURL);

            cJSON_AddItemToObject(jeuiccinfo2, "certificationDataObject", jcertificationDataObject);
        }
    }
    cJSON_AddItemToObject(jdata, "EUICCInfo2", jeuiccinfo2);

    if (jratList) {
        while (ratList) {
            struct cJSON *jrat = cJSON_CreateObject();
            if (ratList->pprIds) {
                cJSON *jPPR = cJSON_CreateArray();
                for (int i = 0; ratList->pprIds[i] != NULL; i++) {
                    cJSON_AddItemToArray(jPPR, cJSON_CreateString(ratList->pprIds[i]));
                }
                cJSON_AddItemToObject(jrat, "pprIds", jPPR);
            }
            if (ratList->allowedOperators) {
                cJSON *jAllowedOperators = cJSON_CreateArray();
                const struct es10b_operation_id *rptr = ratList->allowedOperators;
                while (rptr) {
                    cJSON *joperator = cJSON_CreateObject();
                    cJSON_AddStringOrNullToObject(joperator, "plmn", rptr->plmn);
                    cJSON_AddStringOrNullToObject(joperator, "gid1", rptr->gid1);
                    cJSON_AddStringOrNullToObject(joperator, "gid2", rptr->gid2);
                    cJSON_AddItemToArray(jAllowedOperators, joperator);
                    rptr = rptr->next;
                }
                cJSON_AddItemToObject(jrat, "allowedOperators", jAllowedOperators);
            }
            if (ratList->pprFlags) {
                cJSON *jFlags = cJSON_CreateArray();
                for (int i = 0; ratList->pprFlags[i] != NULL; i++) {
                    cJSON_AddItemToArray(jFlags, cJSON_CreateString(ratList->pprFlags[i]));
                }
                cJSON_AddItemToObject(jrat, "pprFlags", jFlags);
            }
            cJSON_AddItemToArray(jratList, jrat);
            ratList = ratList->next;
        }
        cJSON_AddItemToObject(jdata, "rulesAuthorisationTable", jratList);
    }

    jprint_success(jdata);

    return 0;
}

struct applet_entry applet_chip_info = {
    .name = "info",
    .main = applet_main,
};
