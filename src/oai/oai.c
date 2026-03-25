/*
* Licensed to the OpenAirInterface (OAI) Software Alliance under one or more
* contributor license agreements.  See the NOTICE file distributed with
* this work for additional information regarding copyright ownership.
* The OpenAirInterface Software Alliance licenses this file to You under
* the OAI Public License, Version 1.1  (the "License"); you may not use this file
* except in compliance with the License.
* You may obtain a copy of the License at
*
*      http://www.openairinterface.org/?page_id=698
*
* Copyright: Fraunhofer Heinrich Hertz Institute
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*-------------------------------------------------------------------------------
* For more information about the OpenAirInterface (OAI) Software Alliance:
*      contact@openairinterface.org
*/

#define _GNU_SOURCE

#include "oai.h"
#include "alarms/alarms.h"
#include "common/log.h"
#include "netconf/netconf_data.h"
#include "pm_data/pm_data.h"
#include "ves/ves.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>

static oai_data_t current_data = {0};

int oai_init() {

    // initialize regardless of type, only the important subset will be used
    memset(&current_data, 0, sizeof(oai_data_t));
    current_data.nrcelldu.mcc = strdup("");
    current_data.nrcelldu.mnc = strdup("");

    current_data.device_data.gnbName = strdup("");
    current_data.device_data.vendor = strdup("");

    current_data.additional_data.frameType = strdup("");

    for (int i = 0; i < current_data.num_nrcellcu; ++i) {
        current_data.nrcellcu[i].mcc = strdup("");
        current_data.nrcellcu[i].mnc = strdup("");
    }

    return 0;
}

int oai_free() {
    free(current_data.nrcelldu.mcc);
    free(current_data.nrcelldu.mnc);

    free(current_data.device_data.gnbName);
    free(current_data.device_data.vendor);

    free(current_data.additional_data.frameType);
    free(current_data.additional_data.ues);

    for (int i = 0; i < current_data.num_nrcellcu; ++i) {
        free(current_data.nrcellcu[i].mcc);
        free(current_data.nrcellcu[i].mnc);
    }

    memset(&current_data, 0, sizeof(oai_data_t));
    return 0;
}

int oai_data_feed(const oai_data_t *data, node_type_t nt) {
    if(data == 0) {
        log_error("invalid data");
        goto failure;
    }

    ves_info_t ves_info = {0};
    pm_data_info_t pm_data_info = {0};

    #define UPDATE_NONE             0x00000000
    #define UPDATE_FULL             0xFFFFFFFF
    #define UPDATE_BWP_DL           0x00000001
    #define UPDATE_BWP_UL           0x00000002
    #define UPDATE_NRCELLDU         0x00000004
    #define UPDATE_NRCELLCU         0x00000008

    uint32_t update_type = UPDATE_NONE;

    if(data->device_data.gnbId != current_data.device_data.gnbId) {
        //gnbId changed

        update_type = UPDATE_FULL;
        asprintf(&ves_info.managed_element_id, "%d", data->device_data.gnbId);

        current_data.device_data.gnbId = data->device_data.gnbId;
    }

    if(strcmp(data->device_data.gnbName, current_data.device_data.gnbName)) {
        //gnbName changed

        update_type = UPDATE_FULL;

        free(current_data.device_data.gnbName);
        current_data.device_data.gnbName = strdup(data->device_data.gnbName);
    }

    if(strcmp(data->device_data.vendor, current_data.device_data.vendor)) {
        //vendor changed

        ves_info.vendor = strdup(data->device_data.vendor);
        pm_data_info.vendor = strdup(data->device_data.vendor);

        free(current_data.device_data.vendor);
        current_data.device_data.vendor = strdup(data->device_data.vendor);
    }

    if(NODE_HAS_DU(nt) && memcmp(&data->bwp[0], &current_data.bwp[0], sizeof(oai_bwp_data_t))) {
        //downlink BWP changed

        update_type |= UPDATE_BWP_DL;

        current_data.bwp[0] = data->bwp[0];
    }

    if(NODE_HAS_DU(nt) && memcmp(&data->bwp[1], &current_data.bwp[1], sizeof(oai_bwp_data_t))) {
        //uplink BWP changed

        update_type |= UPDATE_BWP_UL;

        current_data.bwp[1] = data->bwp[1];
    }

    if(NODE_HAS_DU(nt) &&
       ((data->nrcelldu.ssbFrequency != current_data.nrcelldu.ssbFrequency) ||
        (data->nrcelldu.arfcnDL != current_data.nrcelldu.arfcnDL) ||
        (data->nrcelldu.bSChannelBwDL != current_data.nrcelldu.bSChannelBwDL) ||
        (data->nrcelldu.arfcnUL != current_data.nrcelldu.arfcnUL) ||
        (data->nrcelldu.bSChannelBwUL != current_data.nrcelldu.bSChannelBwUL) ||
        (data->nrcelldu.nRPCI != current_data.nrcelldu.nRPCI) ||
        (data->nrcelldu.nRTAC != current_data.nrcelldu.nRTAC) ||
        strcmp(data->nrcelldu.mcc, current_data.nrcelldu.mcc) ||
        strcmp(data->nrcelldu.mnc, current_data.nrcelldu.mnc) ||
        (data->nrcelldu.sd != current_data.nrcelldu.sd) ||
        (data->nrcelldu.sst != current_data.nrcelldu.sst)
        || (data->nrcelldu.ssbSubCarrierSpacing != current_data.nrcelldu.ssbSubCarrierSpacing)
        || (data->nrcelldu.ssbPeriodicity != current_data.nrcelldu.ssbPeriodicity)
        || (data->nrcelldu.ssbOffset != current_data.nrcelldu.ssbOffset)
        || (data->nrcelldu.ssbDuration != current_data.nrcelldu.ssbDuration)
       )
    ) {
        //nrcelldu changed

        update_type |= UPDATE_NRCELLDU;

        current_data.nrcelldu.ssbFrequency = data->nrcelldu.ssbFrequency;
        current_data.nrcelldu.arfcnDL = data->nrcelldu.arfcnDL;
        current_data.nrcelldu.bSChannelBwDL = data->nrcelldu.bSChannelBwDL;
        current_data.nrcelldu.arfcnUL = data->nrcelldu.arfcnUL;
        current_data.nrcelldu.bSChannelBwUL = data->nrcelldu.bSChannelBwUL;
        current_data.nrcelldu.nRPCI = data->nrcelldu.nRPCI;
        current_data.nrcelldu.nRTAC = data->nrcelldu.nRTAC;
        free(current_data.nrcelldu.mcc);
        current_data.nrcelldu.mcc = strdup(data->nrcelldu.mcc);
        free(current_data.nrcelldu.mnc);
        current_data.nrcelldu.mnc = strdup(data->nrcelldu.mnc);
        current_data.nrcelldu.sd = data->nrcelldu.sd;
        current_data.nrcelldu.sst = data->nrcelldu.sst;
        current_data.nrcelldu.ssbSubCarrierSpacing = data->nrcelldu.ssbSubCarrierSpacing;
        current_data.nrcelldu.ssbPeriodicity = data->nrcelldu.ssbPeriodicity;
        current_data.nrcelldu.ssbOffset = data->nrcelldu.ssbOffset;
        current_data.nrcelldu.ssbDuration = data->nrcelldu.ssbDuration;
    }

    if (NODE_HAS_CUCP(nt)) {
        bool needs_update = current_data.num_nrcellcu != data->num_nrcellcu;
        if (!needs_update) {
            // if no update, check individual fields, otherwise surely needs update
            for (int i = 0; i < current_data.num_nrcellcu; ++i) {
                oai_nrcellcu_data_t *c = &current_data.nrcellcu[i], *n = &data->nrcellcu[i];
                needs_update = (c->cellLocalId != n->cellLocalId)
                    || (strcmp(c->mcc, n->mcc) != 0)
                    || (strcmp(c->mnc, n->mnc) != 0)
                    || (c->sst != n->sst)
                    || (c->sd != n->sd);
                if (needs_update)
                    break;
            }
        }
        if (needs_update) {
            // Problem: updating the nrcellcu list might include a change in
            // the list length. This becomes a problem if we attempted to only
            // update the part of the list as is done in e.g.
            // netconf_data_update_nrcelldu(): it uses internally arrays and
            // just overwrites some pointers. But since the length changes, we
            // would need to take extra care... Since this might be buggy, just
            // update ALL for the moment.
            update_type |= UPDATE_FULL;

            for (int i = 0; i < current_data.num_nrcellcu; ++i) {
                free(current_data.nrcellcu[i].mcc);
                free(current_data.nrcellcu[i].mnc);
            }
            free(current_data.nrcellcu);

            current_data.num_nrcellcu = data->num_nrcellcu;
            current_data.nrcellcu = calloc(current_data.num_nrcellcu, sizeof(*current_data.nrcellcu));
            for (int i = 0; i < current_data.num_nrcellcu; ++i) {
                current_data.nrcellcu[i].cellLocalId = data->nrcellcu[i].cellLocalId;
                current_data.nrcellcu[i].mcc = strdup(data->nrcellcu[i].mcc);
                current_data.nrcellcu[i].mnc = strdup(data->nrcellcu[i].mnc);
                current_data.nrcellcu[i].sst = data->nrcellcu[i].sst;
                current_data.nrcellcu[i].sd = data->nrcellcu[i].sd;
            }
        }
    }

    int rc;
    if(update_type == UPDATE_FULL) {
        rc = netconf_data_update_full(data, nt);
        if(rc) {
            log_error("netconf_data_update_full failed");
            goto failure;
        }
    }
    else {
        if(NODE_HAS_DU(nt) && (update_type & UPDATE_BWP_DL)) {
            rc = netconf_data_update_bwp_dl(data);
            if(rc) {
                log_error("netconf_data_update_bwp_dl failed");
                goto failure;
            }
        }

        if(NODE_HAS_DU(nt) && (update_type & UPDATE_BWP_UL)) {
            rc = netconf_data_update_bwp_ul(data);
            if(rc) {
                log_error("netconf_data_update_bwp_ul failed");
                goto failure;
            }
        }

        if(NODE_HAS_DU(nt) && (update_type & UPDATE_NRCELLDU)) {
            rc = netconf_data_update_nrcelldu(data);
            if(rc) {
                log_error("netconf_data_update_nrcelldu failed");
                goto failure;
            }
        }

        if (NODE_HAS_CUCP(nt) && (update_type & UPDATE_NRCELLCU)) {
            /* does not exist, handled by UPDATE_FULL for the moment; see in
             * the block for checking the necessity for update for more info */
            //rc = netconf_data_update_nrcellcu(data);
        }
    }

    rc = ves_set_info(&ves_info);
    if(rc) {
        log_error("ves_set_info failed");
        goto failure;
    }

    rc = pm_data_set_info(&pm_data_info);
    if(rc) {
        log_error("pm_data_set_info failed");
        goto failure;
    }

    if (NODE_HAS_DU(nt)) {
        long int pdcpsduvolumeul = data->additional_data.PdcpSduVolumeUl;
        long int pdcpsduvolumedl = data->additional_data.PdcpSduVolumeDl;
        long int pdcppduvolumeul = data->additional_data.PdcpPduVolumeUl;
        long int pdcppduvolumedl = data->additional_data.PdcpPduVolumeDl;
        long int ue_thp_dl = 0;
        long int ue_thp_ul = 0;
        long int ue_thp_unres_dl = 0;
        long int ue_thp_unres_ul = 0;
        for(int i = 0; i < data->additional_data.numUes; i++) {
            ue_thp_dl += data->additional_data.ues_thp[i].dl;
            ue_thp_ul += data->additional_data.ues_thp[i].ul;
            ue_thp_unres_dl += data->additional_data.ues_thp_unres[i].dl;
            ue_thp_unres_ul += data->additional_data.ues_thp_unres[i].ul;
        }

        pm_data_t pm_data = {
            .numUes = data->additional_data.numUes,
            .load = data->additional_data.load,
            .ue_thp_dl_sum = ue_thp_dl,
            .ue_thp_ul_sum = ue_thp_ul,
            .ue_thp_unres_dl_sum = ue_thp_unres_dl,
            .ue_thp_unres_ul_sum = ue_thp_unres_ul,
            .pdcp_sdu_volume_ul = pdcpsduvolumeul,
            .pdcp_sdu_volume_dl = pdcpsduvolumedl,
            .pdcp_pdu_volume_ul = pdcppduvolumeul,
            .pdcp_pdu_volume_dl = pdcppduvolumedl,
        };

        rc = pm_data_feed(&pm_data);
        if(rc) {
            log_error("pm_data_feed failed");
            goto failure;
        }

        alarms_data_t alarms_data = {
            .load = data->additional_data.load,
        };

        rc = alarms_data_feed(&alarms_data);
        if(rc) {
            log_error("alarms_data_feed failed");
            goto failure;
        }
    }

    if (NODE_HAS_CUUP(nt)) {
        long int pdcpsduvolumeul = data->additional_data.PdcpSduVolumeUl;
        long int pdcpsduvolumedl = data->additional_data.PdcpSduVolumeDl;
        long int pdcppduvolumeul = data->additional_data.PdcpPduVolumeUl;
        long int pdcppduvolumedl = data->additional_data.PdcpPduVolumeDl;

        pm_data_t pm_data = {
            .numUes = data->additional_data.numUes,
            .load = data->additional_data.load,
            .pdcp_sdu_volume_ul = pdcpsduvolumeul,
            .pdcp_sdu_volume_dl = pdcpsduvolumedl,
            .pdcp_pdu_volume_ul = pdcppduvolumeul,
            .pdcp_pdu_volume_dl = pdcppduvolumedl,
        };

        rc = pm_data_feed(&pm_data);
        if(rc) {
            log_error("pm_data_feed failed");
            goto failure;
        }

        alarms_data_t alarms_data = {
            .load = data->additional_data.load,
        };

        rc = alarms_data_feed(&alarms_data);
        if(rc) {
            log_error("alarms_data_feed failed");
            goto failure;
        }
    }
    if (NODE_HAS_CUCP(nt)) {
        /* TODO */
      /*
        alarms_data_t alarms_data = {
           .num_du = data->additional_data.num_dus,
        };

        rc = alarms_data_feed(&alarms_data);
        if(rc) {
            log_error("alarms_data_feed failed");
            goto failure;
        }
        */
    }

    if (NODE_HAS_FLEXRIC(nt)) {
        /* TODO */
      /*
        alarms_data_t alarms_data = {
           .num_du = data->additional_data.num_dus,
        };

        rc = alarms_data_feed(&alarms_data);
        if(rc) {
            log_error("alarms_data_feed failed");
            goto failure;
        }
        */
    }

    free(pm_data_info.vendor);
    free(ves_info.managed_element_id);
    free(ves_info.vendor);

    return 0;

failure:
    free(pm_data_info.vendor);
    free(ves_info.managed_element_id);
    free(ves_info.vendor);

    return 1;
}
