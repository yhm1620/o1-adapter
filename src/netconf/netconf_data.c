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
#include "netconf_data.h"
#include "netconf.h"
#include "common/log.h"
#include "netconf_session.h"
#include "telnet/telnet.h"
#include "pm_data/pm_data.h";


#include <sysrepo.h>
#include <libyang/libyang.h>

#define MAX_XPATH_ENTRIES 200

static char *xpath_running[MAX_XPATH_ENTRIES] = {0};
static char *values_running[MAX_XPATH_ENTRIES] = {0};

static char *xpath_operational[MAX_XPATH_ENTRIES] = {0};
static char *values_operational[MAX_XPATH_ENTRIES] = {0};

static const char *MANAGED_ELEMENT_XPATH = 0;
static const char *MANAGED_ELEMENT_XPATH_OPER = 0;
static const char *GNBDU_FUNCTION_XPATH = 0;
static const char *BWP_DOWNLINK_XPATH = 0;
static const char *BWP_UPLINK_XPATH = 0;
static const char *NRCELLDU_XPATH = 0;
static const char *NPNIDENTITYLIST_XPATH = 0;
static const char *ALARMLIST_XPATH = 0;
static const char **ALARM_XPATH = 0;
static const char **ALARM_XPATH_OPER = 0;

static const char *COMMONMEASUREMENT_XPATH = 0;
static const char *PERFMETRICJOBSGRP_XPATH = 0;

static const char *NRSECTORCARRIER_XPATH = 0;

static const char *NRCELLCU_XPATH = 0;
static const char *NRFREQRELATION_XPATH=0;
static const char *GNBCUCP_FUNCTION_XPATH = 0;

static const config_t *netconf_config = 0;
static const alarm_t **netconf_alarms = 0;
static sr_subscription_ctx_t *netconf_data_subscription = 0;

static int netconf_data_register_callbacks();
static int netconf_data_unregister_callbacks();
static int netconf_data_edit_callback(sr_session_ctx_t *session, uint32_t sub_id, const char *module_name, const char *xpath_running, sr_event_t event, uint32_t request_id, void *private_data);

int netconf_data_init(const config_t *config) {
    if(config == 0) {
        log_error("config is null");
        goto failure;
    }

    netconf_config = config;
    netconf_alarms = 0;
    netconf_data_subscription = 0;

    MANAGED_ELEMENT_XPATH = 0;
    MANAGED_ELEMENT_XPATH_OPER = 0;
    GNBDU_FUNCTION_XPATH = 0;
    BWP_DOWNLINK_XPATH = 0;
    BWP_UPLINK_XPATH = 0;
    NRCELLDU_XPATH = 0;
    NPNIDENTITYLIST_XPATH = 0;
    ALARM_XPATH = 0;
    ALARM_XPATH_OPER = 0;

    PERFMETRICJOBSGRP_XPATH = 0;
    COMMONMEASUREMENT_XPATH = 0;


    NRSECTORCARRIER_XPATH = 0;

    NRCELLCU_XPATH = 0;
    NRFREQRELATION_XPATH = 0;
    GNBCUCP_FUNCTION_XPATH = 0;

    return 0;

failure:
    return 1;
}

int netconf_data_alarms_init(const alarm_t **alarms) {
    int alarms_no = 0;
    netconf_alarms = alarms;
    while(*netconf_alarms) {
        netconf_alarms++;
        alarms_no++;
    }

    netconf_alarms = alarms;

    ALARM_XPATH = (const char**)malloc(sizeof(char *) * alarms_no);
    if(ALARM_XPATH == 0) {
        log_error("malloc failed");
        goto failed;
    }

    for(int i = 0; i < alarms_no; i++) {
        ALARM_XPATH[i] = 0;
    }

    ALARM_XPATH_OPER = (const char**)malloc(sizeof(char *) * alarms_no);
    if(ALARM_XPATH_OPER == 0) {
        log_error("malloc failed");
        goto failed;
    }

    for(int i = 0; i < alarms_no; i++) {
        ALARM_XPATH_OPER[i] = 0;
    }

    return 0;
failed:
    free(ALARM_XPATH);
    ALARM_XPATH = 0;
    free(ALARM_XPATH_OPER);
    ALARM_XPATH_OPER = 0;
    return 1;
}

int netconf_data_free() {
    for(int i = 0; i < MAX_XPATH_ENTRIES; i++) {
        free(xpath_running[i]);
        xpath_running[i] = 0;
        free(values_running[i]);
        values_running[i] = 0;

        free(xpath_operational[i]);
        xpath_operational[i] = 0;
        free(values_operational[i]);
        values_operational[i] = 0;
    }

    free(ALARM_XPATH);
    ALARM_XPATH = 0;

    free(ALARM_XPATH_OPER);
    ALARM_XPATH_OPER = 0;

    MANAGED_ELEMENT_XPATH = 0;
    MANAGED_ELEMENT_XPATH_OPER = 0;
    GNBDU_FUNCTION_XPATH = 0;
    BWP_DOWNLINK_XPATH = 0;
    BWP_UPLINK_XPATH = 0;
    NRCELLDU_XPATH = 0;
    NPNIDENTITYLIST_XPATH = 0;
    ALARMLIST_XPATH = 0;

    NRSECTORCARRIER_XPATH = 0;

    NRCELLCU_XPATH = 0;
    NRFREQRELATION_XPATH = 0;
    GNBCUCP_FUNCTION_XPATH = 0;

    netconf_data_unregister_callbacks();

    return 0;
}


#define ASPRINTF_OR_FAIL(ACTION, VAR, ...) \
  do { \
    asprintf(VAR, __VA_ARGS__); \
    if(VAR == 0) { \
        log_error("asprintf failed"); \
        ACTION; \
    } \
  } while (0)

#define STRDUP_OR_FAIL(ACTION, VAR, STR) \
  do { \
    VAR = strdup(STR); \
    if(VAR == 0) { \
        log_error("asprintf failed"); \
        ACTION; \
    } \
  } while (0)

static int netconf_data_update_perf_du(int *k_op) {
    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.UEThpDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.UEThpUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.MeanActiveUeDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.MaxActiveUeDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.MeanActiveUeUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.MaxActiveUeUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.UeUnresVolUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.UeUnresVolDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "RRU.PrbTotDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.RlcPacketDropRateDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    return 0;
}

static int netconf_data_update_perf_cuup(int *k_op) {
    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.PdcpSduVolumeUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.PdcpSduVolumeDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.PdcpPduVolumeUl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    STRDUP_OR_FAIL(return 1, values_operational[*k_op], "DRB.PdcpPduVolumeDl");
    ASPRINTF_OR_FAIL(return 1, &xpath_operational[*k_op], "%s/attributes/SupportedPerfMetricGroups/performanceMetrics", MANAGED_ELEMENT_XPATH_OPER);
    (*k_op)++;

    return 0;
}

static int netconf_data_update_du(int *k_run, const oai_data_t *oai) {
    ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-gnbdufunction:GNBDUFunction[id='ManagedElement=%s,GNBDUFunction=%d']", MANAGED_ELEMENT_XPATH, netconf_config->info.node_id, netconf_config->info.gnb_du_id);
    GNBDU_FUNCTION_XPATH = xpath_running[*k_run];
    (*k_run)++;

        STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", GNBDU_FUNCTION_XPATH);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->device_data.gnbId);
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBId", GNBDU_FUNCTION_XPATH);
        (*k_run)++;

        STRDUP_OR_FAIL(return 1, values_running[*k_run], "32");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBIdLength", GNBDU_FUNCTION_XPATH);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", netconf_config->info.gnb_du_id);
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBDUId", GNBDU_FUNCTION_XPATH);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s-DU-%d", oai->device_data.gnbName, netconf_config->info.gnb_du_id);
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBDUName", GNBDU_FUNCTION_XPATH);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-bwp:BWP[id='Downlink']", GNBDU_FUNCTION_XPATH);
        BWP_DOWNLINK_XPATH = xpath_running[*k_run];
        (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[0].subCarrierSpacing);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/subCarrierSpacing", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s", "DL");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bwpContext", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], (oai->bwp[0].isInitialBwp) ? "INITIAL" : "OTHER");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/isInitialBwp", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "NORMAL");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cyclicPrefix", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[0].startRB);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/startRB", BWP_DOWNLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[0].numberOfRBs);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/numberOfRBs", BWP_DOWNLINK_XPATH);
            (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-bwp:BWP[id='Uplink']", GNBDU_FUNCTION_XPATH);
        BWP_UPLINK_XPATH = xpath_running[*k_run];
        (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", BWP_UPLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[1].subCarrierSpacing);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/subCarrierSpacing", BWP_UPLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s", "UL");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bwpContext", BWP_UPLINK_XPATH);
            (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], (oai->bwp[1].isInitialBwp) ? "INITIAL" : "OTHER");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/isInitialBwp", BWP_UPLINK_XPATH);
            (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "NORMAL");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cyclicPrefix", BWP_UPLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[1].startRB);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/startRB", BWP_UPLINK_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->bwp[1].numberOfRBs);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/numberOfRBs", BWP_UPLINK_XPATH);
            (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-nrcelldu:NRCellDU[id='ManagedElement=%s,GNBDUFunction=%d,NRCellDu=0']", GNBDU_FUNCTION_XPATH, netconf_config->info.node_id, netconf_config->info.gnb_du_id);
        NRCELLDU_XPATH = xpath_running[*k_run];
        (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", netconf_config->info.cell_local_id);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cellLocalId", NRCELLDU_XPATH);
            (*k_run)++;

            char sdHex[9];
            sprintf(sdHex, "%06x", oai->nrcelldu.sd);

            sdHex[8] = 0;
            sdHex[7] = sdHex[5];
            sdHex[6] = sdHex[4];
            sdHex[5] = ':';
            sdHex[4] = sdHex[3];
            sdHex[3] = sdHex[2];
            sdHex[2] = ':';

            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/pLMNInfoList[mcc='%s'][mnc='%s'][sd='%s'][sst='%d']", NRCELLDU_XPATH, oai->nrcelldu.mcc, oai->nrcelldu.mnc, sdHex, oai->nrcelldu.sst);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/nPNIdentityList[idx='%d']", NRCELLDU_XPATH, 0);
            NPNIDENTITYLIST_XPATH = xpath_running[*k_run];
            (*k_run)++;

                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/plmnid[mcc='%s'][mnc='%s']", NPNIDENTITYLIST_XPATH, oai->nrcelldu.mcc, oai->nrcelldu.mnc);
                (*k_run)++;

                STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/cAGIdList", NPNIDENTITYLIST_XPATH);
                (*k_run)++;

                STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/nIDList", NPNIDENTITYLIST_XPATH);
                (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.nRPCI);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/nRPCI", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.arfcnDL);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/arfcnDL", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.arfcnUL);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/arfcnUL", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.bSChannelBwDL);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bSChannelBwDL", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.bSChannelBwUL);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bSChannelBwUL", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "2023-06-06T00:00:00Z");   //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringStartTime", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "2023-06-06T00:00:00Z");   //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringStopTime", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", 1);  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringWindowDuration", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", 1);  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringWindowStartingOffset", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", 1);  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringWindowPeriodicity", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", 1);  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringOccasionInterval", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", 1);  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/rimRSMonitoringOccasionStartingOffset", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.ssbFrequency);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/ssbFrequency", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.ssbPeriodicity);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/ssbPeriodicity", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.ssbSubCarrierSpacing);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/ssbSubCarrierSpacing", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.ssbOffset);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/ssbOffset", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrcelldu.ssbDuration);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/ssbDuration", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "Tuf=Jy,H:u=|");  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/nRSectorCarrierRef", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "Tuf=Jy,H:u=|");  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/victimSetRef", NRCELLDU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "Tuf=Jy,H:u=|");  //checkAL
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/aggressorSetRef", NRCELLDU_XPATH);
            (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-nrsectorcarrier:NRSectorCarrier[id='ManagedElement=%s, GNBDUFunction=%d']", GNBDU_FUNCTION_XPATH, netconf_config->info.node_id, netconf_config->info.gnb_du_id);
        NRSECTORCARRIER_XPATH = xpath_running[*k_run];
        (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s", oai->nrsectcarr.txDirection); //checkRS
            values_running[*k_run] = strdup("UL");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/txDirection", NRSECTORCARRIER_XPATH);
            (*k_run)++;


            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.configuredMaxTxPower);
            //STRDUP_OR_FAIL(return 1, values_running[*k_run], "50");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/configuredMaxTxPower", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.configuredMaxTxEIRP);
            //values_running[*k_run] = strdup("100");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/configuredMaxTxEIRP", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.arfcnDL);
            //values_running[*k_run] = strdup("104");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/arfcnDL", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.arfcnUL);
            //values_running[*k_run] = strdup("104");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/arfcnUL", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.bSChannelBwDL); //checkRS
            STRDUP_OR_FAIL(return 1, values_running[*k_run], "60");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bSChannelBwDL", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrsectcarr.bSChannelBwUL); //checkRS
            STRDUP_OR_FAIL(return 1, values_running[*k_run], "60");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/bSChannelBwUL", NRSECTORCARRIER_XPATH);
            (*k_run)++;

            //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s", oai->nrsectcarr.sectorEquipmentFunctionRef);
            STRDUP_OR_FAIL(return 1, values_running[*k_run], "Tuf=Jy,H:u=|");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/sectorEquipmentFunctionRef", NRSECTORCARRIER_XPATH);
            (*k_run)++;

    return 0;
}

static int netconf_data_update_cucp(int *k_run, const oai_data_t *oai) {

    ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-gnbcucpfunction:GNBCUCPFunction[id='ManagedElement=%s,GNBCUCPFunction=%d']", MANAGED_ELEMENT_XPATH, netconf_config->info.node_id, netconf_config->info.gnb_cu_id);
    GNBCUCP_FUNCTION_XPATH = xpath_running[*k_run];
    (*k_run)++;

        STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", GNBCUCP_FUNCTION_XPATH);
        (*k_run)++;

	      ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->device_data.gnbId);
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBId", GNBCUCP_FUNCTION_XPATH);
        (*k_run)++;

	      STRDUP_OR_FAIL(return 1, values_running[*k_run], "32");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBIdLength", GNBCUCP_FUNCTION_XPATH);
        (*k_run)++;

        STRDUP_OR_FAIL(return 1, values_running[*k_run], oai->device_data.gnbName);
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/gNBCUName", GNBCUCP_FUNCTION_XPATH);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/pLMNId[mcc='%s'][mnc='%s']", GNBCUCP_FUNCTION_XPATH, "001", "01");
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/qceIdMappingInfoList[idx='%d']", GNBCUCP_FUNCTION_XPATH, 0);
        (*k_run)++;

        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/qceIdMappingInfoList[idx='%d']/pLMNTarget[mcc='%s'][mnc='%s']", GNBCUCP_FUNCTION_XPATH, 0, "001", "01");
        (*k_run)++;

        for (int i = 0; i < oai->num_nrcellcu; ++i) {

            const oai_nrcellcu_data_t *nrcellcu = &oai->nrcellcu[i];

        // intentionally left aligned to mark this is the "root leaf" of the
        // following elements (like for NRCELLDU)
        ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-nrcellcu:NRCellCU[id='ManagedElement=%s,NRCellCu=%d']", GNBCUCP_FUNCTION_XPATH, netconf_config->info.node_id, i);
        NRCELLCU_XPATH = xpath_running[*k_run];
        (*k_run)++;

            STRDUP_OR_FAIL(return 1, values_running[*k_run], "1");
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/priorityLabel", NRCELLCU_XPATH);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", nrcellcu->cellLocalId);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cellLocalId", NRCELLCU_XPATH);
            (*k_run)++;

		        char sdHex[9];
            int sd = nrcellcu->sd;
            sprintf(sdHex, "%02x:%02x:%02x", (sd >> 16) & 0xff, (sd >> 8) & 0xff, sd & 0xff);
            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/pLMNInfoList[mcc='%s'][mnc='%s'][sd='%s'][sst='%d']", NRCELLCU_XPATH, nrcellcu->mcc, nrcellcu->mnc, sdHex, nrcellcu->sst);
            (*k_run)++;

            ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/_3gpp-nr-nrm-nrfreqrelation:NRFreqRelation[id='ManagedElement=%s,NRFreqRelation=%d']", NRCELLCU_XPATH, netconf_config->info.node_id, i);
            NRFREQRELATION_XPATH = xpath_running[*k_run];
            (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.qRxLevMin);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "-100");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/qRxLevMin", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.threshXHighP);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "40");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/threshXHighP", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.threshXHighQ);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "30");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/threshXHighQ", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.threshXLowP);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "5");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/threshXLowP", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.threshXLowQ);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "5");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/threshXLowQ", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.tReselectionNR);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "2");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/tReselectionNR", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.tReselectionNRSfHigh);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "75");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/tReselectionNRSfHigh", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.tReselectionNRSfMedium);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "50");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/tReselectionNRSfMedium", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%s", oai->nrfreqrel.nRFrequencyRef);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "ManagedElement=oai");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/nRFrequencyRef", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.cellReselectionPriority);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "32");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cellReselectionPriority", NRFREQRELATION_XPATH);
                (*k_run)++;

                //ASPRINTF_OR_FAIL(return 1, &values_running[*k_run], "%d", oai->nrfreqrel.cellReselectionSubPriority);
                STRDUP_OR_FAIL(return 1, values_running[*k_run], "2");
                ASPRINTF_OR_FAIL(return 1, &xpath_running[*k_run], "%s/attributes/cellReselectionSubPriority", NRFREQRELATION_XPATH);
                (*k_run)++;
        }

    return 0;
}

void updatePerformanceMetricsNames(){
    sr_data_t *data = NULL;
    int p_counter = 5;
    if(PERFMETRICJOBSGRP_XPATH){
        int rc = sr_get_data(netconf_session_running, PERFMETRICJOBSGRP_XPATH, 0, 0, 0, &data);
        if (rc != SR_ERR_OK) {
            return rc;
        }
        struct lyd_node *managed_element = data->tree;
        struct lyd_node_inner *managed_element_inner = (struct lyd_node_inner *)managed_element;
        struct lyd_node *first_child = managed_element_inner->child;
        struct lyd_node *perfmetricjob = first_child->next;
        struct lyd_node_inner *perfmetricjob_inner = (struct lyd_node_inner *)perfmetricjob;
        struct lyd_node *attributes = perfmetricjob_inner->child->next;
        struct lyd_node_inner *attributes_inner = (struct lyd_node_inner *)attributes;
        struct lyd_node_inner *attribute = attributes_inner->child;
        int i =0;
        while(attribute->next){
            if(strcmp(attribute->schema->name, "performanceMetrics") == 0){
                performanceMetricsNames[i] = lyd_get_value(attribute);
                i++;
            }
            attribute = attribute->next;
        }
        for(i; i<MAXMETRICS;i++){
            performanceMetricsNames[i] = NULL;
        }
    };
}

int netconf_data_update_full(const oai_data_t *oai, node_type_t nt) {
    int rc = 0;

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    if(MANAGED_ELEMENT_XPATH) {
        rc = sr_delete_item(netconf_session_running, MANAGED_ELEMENT_XPATH, SR_EDIT_STRICT);
        if(rc != SR_ERR_OK) {
            log_error("sr_delete_item failure");
            goto failure;
        }

        rc = sr_apply_changes(netconf_session_running, 0);
        if(rc != SR_ERR_OK) {
            log_error("sr_apply_changes failed");
            goto failure;
        }
    }

    for(int i = 0; i < MAX_XPATH_ENTRIES; i++) {
        free(xpath_running[i]);
        xpath_running[i] = 0;
        free(values_running[i]);
        values_running[i] = 0;

        free(xpath_operational[i]);
        xpath_operational[i] = 0;
        free(values_operational[i]);
        values_operational[i] = 0;
    }

    MANAGED_ELEMENT_XPATH = 0;
    MANAGED_ELEMENT_XPATH_OPER = 0;
    GNBDU_FUNCTION_XPATH = 0;
    BWP_DOWNLINK_XPATH = 0;
    BWP_UPLINK_XPATH = 0;
    NRCELLDU_XPATH = 0;
    NPNIDENTITYLIST_XPATH = 0;
    ALARMLIST_XPATH = 0;

    PERFMETRICJOBSGRP_XPATH = 0;
    COMMONMEASUREMENT_XPATH = 0;


    NRSECTORCARRIER_XPATH = 0;

    NRCELLCU_XPATH = 0;
    NRFREQRELATION_XPATH = 0;
    GNBCUCP_FUNCTION_XPATH = 0;

    int k_running = 0, k_operational = 0;

    ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "/_3gpp-common-managed-element:ManagedElement[id='ManagedElement=%s']", netconf_config->info.node_id);
    MANAGED_ELEMENT_XPATH = xpath_running[k_running];
    k_running++;

    ASPRINTF_OR_FAIL(return 1, &xpath_running[k_running], "%s/PerfMetricJob[id='ManagedElement=%s']", MANAGED_ELEMENT_XPATH, netconf_config->info.node_id);
    PERFMETRICJOBSGRP_XPATH = xpath_running[k_running];
    k_running++;


        STRDUP_OR_FAIL(return 1, values_running[k_running], "1");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[k_running], "%s/attributes/granularityPeriod", PERFMETRICJOBSGRP_XPATH);
        k_running++;


        STRDUP_OR_FAIL(return 1, values_running[k_running], "DRB.MeanActiveUeDl");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[k_running], "%s/attributes/performanceMetrics", PERFMETRICJOBSGRP_XPATH);
        k_running++;


        STRDUP_OR_FAIL(return 1, values_running[k_running], "5");
        ASPRINTF_OR_FAIL(return 1, &xpath_running[k_running], "%s/attributes/fileReportingPeriod", PERFMETRICJOBSGRP_XPATH);
        k_running++;

    ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "/_3gpp-common-managed-element:ManagedElement[id='ManagedElement=%s']", netconf_config->info.node_id);
    MANAGED_ELEMENT_XPATH_OPER = xpath_operational[k_operational];
    k_operational++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/priorityLabel", MANAGED_ELEMENT_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_operational[k_running], "ip-v4-address=%s", netconf_config->network.host);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_running], "%s/attributes/dnPrefix", MANAGED_ELEMENT_XPATH);
        k_running++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], netconf_config->info.location_name);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/locationName", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], netconf_config->info.managed_by);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/managedBy", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], netconf_config->info.managed_element_type);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/managedElementTypeList", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], oai->device_data.vendor);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/vendorName", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], netconf_config->software_version);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/swVersion", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/SupportedPerfMetricGroups", MANAGED_ELEMENT_XPATH_OPER);
        k_operational++;

            if (NODE_HAS_DU(nt) && netconf_data_update_perf_du(&k_operational) != 0) {
                log_error("netconf_data_update_perf_du() failed"); \
                goto failure;
            }

            if (NODE_HAS_CUUP(nt) && netconf_data_update_perf_cuup(&k_operational) != 0) {
                log_error("netconf_data_update_perf_cuup() failed"); \
                goto failure;
            }

            STRDUP_OR_FAIL(goto failure, values_operational[k_operational], "900");
            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/SupportedPerfMetricGroups/granularityPeriods", MANAGED_ELEMENT_XPATH_OPER);
            k_operational++;

            STRDUP_OR_FAIL(goto failure, values_operational[k_operational], "FILE_BASED_LOC_SET_BY_PRODUCER");
            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/SupportedPerfMetricGroups/reportingMethods", MANAGED_ELEMENT_XPATH_OPER);
            k_operational++;

            STRDUP_OR_FAIL(goto failure, values_operational[k_operational], "FILE_BASED_LOC_SET_BY_CONSUMER");
            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/SupportedPerfMetricGroups/reportingMethods", MANAGED_ELEMENT_XPATH_OPER);
            k_operational++;


        if (NODE_HAS_DU(nt) && netconf_data_update_du(&k_running, oai) != 0) {
          log_error("netconf_data_update_du() failed");
          goto failure;
        }

        if (NODE_HAS_CUCP(nt) && netconf_data_update_cucp(&k_running, oai) != 0) {
          log_error("netconf_data_update_cucp() failed");
          goto failure;
        }


        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/_3gpp-common-managed-element:AlarmList[id='ManagedElement=%s,AlarmList=1']", MANAGED_ELEMENT_XPATH, netconf_config->info.node_id);
        ALARMLIST_XPATH = xpath_running[k_running];
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/_3gpp-common-managed-element:AlarmList[id='ManagedElement=%s,AlarmList=1']", MANAGED_ELEMENT_XPATH, netconf_config->info.node_id);
        k_operational++;


        const alarm_t **alarm = netconf_alarms;
        int i = 0;
        while(*alarm) {
            if (!(*alarm)->object_instance) {
                // the alarm has no object instance (likely not the right alarm
                // for the current node type), so skip it
                i++;
                alarm++;
                continue;
            }
            ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/alarmRecords[alarmId='%s-%s']", ALARMLIST_XPATH, (*alarm)->object_instance, (*alarm)->alarm);
            ALARM_XPATH[i] = xpath_running[k_running];
            k_running++;

                alarm_severity_t severity = ALARM_SEVERITY_CLEARED;
                if((*alarm)->state != ALARM_STATE_CLEARED) {
                    severity = (*alarm)->severity;
                }

                STRDUP_OR_FAIL(goto failure, values_running[k_running], alarm_severity_to_str(severity));
                ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/perceivedSeverity", ALARM_XPATH[i]);
                k_running++;

            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/alarmRecords[alarmId='%s-%s']", ALARMLIST_XPATH, (*alarm)->object_instance, (*alarm)->alarm);
            ALARM_XPATH_OPER[i] = xpath_operational[k_operational];
            k_operational++;

                STRDUP_OR_FAIL(goto failure, values_operational[k_operational], (*alarm)->object_instance);
                ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/objectInstance", ALARM_XPATH_OPER[i]);
                k_operational++;

                ASPRINTF_OR_FAIL(goto failure, &values_operational[k_operational], "0");
                ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/notificationId", ALARM_XPATH_OPER[i]);
                k_operational++;

                STRDUP_OR_FAIL(goto failure, values_operational[k_operational], alarm_type_to_str((*alarm)->type));
                ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/alarmType", ALARM_XPATH_OPER[i]);
                k_operational++;

                STRDUP_OR_FAIL(goto failure, values_operational[k_operational], "unset");
                ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/probableCause", ALARM_XPATH_OPER[i]);
                k_operational++;

                // alarmChangedTime - not set until data is available
                k_operational++;
                // alarmRaisedTime - not set until data is available
                k_operational++;
                // alarmClearedTime - not set until data is available
                k_operational++;


            i++;
            alarm++;
        }

    if(k_running) {
        for (int i = 0; i < k_running; i++) {
            if(xpath_running[i]) {
                log("[runn] populating %s with %s.. ", xpath_running[i], values_running[i]);
                rc = sr_set_item_str(netconf_session_running, xpath_running[i], values_running[i], 0, 0);
                if(rc != SR_ERR_OK) {
                    log_error("sr_set_item_str failed");
                    goto failure;
                }
            }
        }

        rc = sr_apply_changes(netconf_session_running, 0);
        if(rc != SR_ERR_OK) {
            log_error("sr_apply_changes failed");
            goto failure;
        }
    }

    if(k_operational) {
        for (int i = 0; i < k_operational; i++) {
            if(xpath_operational[i]) {
                log("[oper] populating %s with %s.. ", xpath_operational[i], values_operational[i]);
                rc = sr_set_item_str(netconf_session_operational, xpath_operational[i], values_operational[i], 0, 0);
                if(rc != SR_ERR_OK) {
                    log_error("sr_set_item_str failed");
                    goto failure;
                }
            }
        }

        rc = sr_apply_changes(netconf_session_operational, 0);
        if(rc != SR_ERR_OK) {
            log_error("sr_apply_changes failed");
            goto failure;
        }
    }

    rc = netconf_data_register_callbacks();
    if(rc != 0) {
        log_error("netconf_data_register_callbacks");
        goto failure;
    }

    return 0;

failure:
    for(int i = 0; i < k_running; i++) {
        free(xpath_running[i]);
        xpath_running[i] = 0;
        free(values_running[i]);
        values_running[i] = 0;
    }

    for(int i = 0; i < k_operational; i++) {
        free(xpath_operational[i]);
        xpath_operational[i] = 0;
        free(values_operational[i]);
        values_operational[i] = 0;
    }

    MANAGED_ELEMENT_XPATH = 0;
    GNBDU_FUNCTION_XPATH = 0;
    BWP_DOWNLINK_XPATH = 0;
    BWP_UPLINK_XPATH = 0;
    NRCELLDU_XPATH = 0;
    NPNIDENTITYLIST_XPATH = 0;
    ALARMLIST_XPATH = 0;

    NRSECTORCARRIER_XPATH = 0 ;

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    return 1;
}

int netconf_data_update_bwp_dl(const oai_data_t *oai) {
    int rc = 0;

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    if(oai == 0) {
        log_error("oai is null");
        goto failure;
    }

    if(BWP_DOWNLINK_XPATH == 0) {
        log_error("BWP_DOWNLINK_XPATH is null");
        goto failure;
    }

    // find k_running
    int k_running = 0;
    while(k_running < MAX_XPATH_ENTRIES) {
        if(xpath_running[k_running] == BWP_DOWNLINK_XPATH) {
            break;
        }
        k_running++;
    }

    if(k_running >= MAX_XPATH_ENTRIES) {
        log_error("BWP_DOWNLINK_XPATH not found among running xpaths");
        goto failure;
    }

    int start_k_running = k_running;
    int stop_k_running = k_running;
    while(xpath_running[stop_k_running] && strstr(xpath_running[stop_k_running], BWP_DOWNLINK_XPATH) == xpath_running[stop_k_running]) {
        stop_k_running++;
    }

    rc = sr_delete_item(netconf_session_running, BWP_DOWNLINK_XPATH, SR_EDIT_STRICT);
    if(rc != SR_ERR_OK) {
        log_error("sr_delete_item failure");
        goto failure;
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    for (int i = start_k_running; i < stop_k_running; i++) {
        free(values_running[i]);
        free(xpath_running[i]);
        values_running[i] = 0;
        xpath_running[i] = 0;
    }

    ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/_3gpp-nr-nrm-bwp:BWP[id='Downlink']", GNBDU_FUNCTION_XPATH);
    BWP_DOWNLINK_XPATH = xpath_running[k_running];
    k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/priorityLabel", BWP_DOWNLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[0].subCarrierSpacing);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/subCarrierSpacing", BWP_DOWNLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%s", "DL");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/bwpContext", BWP_DOWNLINK_XPATH);
        k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], (oai->bwp[0].isInitialBwp) ? "INITIAL" : "OTHER");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/isInitialBwp", BWP_DOWNLINK_XPATH);
        k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "NORMAL");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/cyclicPrefix", BWP_DOWNLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[0].startRB);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/startRB", BWP_DOWNLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[0].numberOfRBs);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/numberOfRBs", BWP_DOWNLINK_XPATH);
        k_running++;

    for (int i = start_k_running; i < stop_k_running; i++) {
        if(xpath_running[i]) {
            log("[runn] populating %s with %s.. ", xpath_running[i], values_running[i]);
            rc = sr_set_item_str(netconf_session_running, xpath_running[i], values_running[i], 0, 0);
            if(rc != SR_ERR_OK) {
                log_error("sr_set_item_str failed");
                goto failure;
            }
        }
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    rc = netconf_data_register_callbacks();
    if(rc != 0) {
        log_error("netconf_data_register_callbacks");
        goto failure;
    }

    return 0;

failure:
    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    return 1;
}

int netconf_data_update_bwp_ul(const oai_data_t *oai) {
    int rc = 0;

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    if(oai == 0) {
        log_error("oai is null");
        goto failure;
    }

    if(BWP_UPLINK_XPATH == 0) {
        log_error("BWP_UPLINK_XPATH is null");
        goto failure;
    }

    // find k
    int k_running = 0;
    while(k_running < MAX_XPATH_ENTRIES) {
        if(xpath_running[k_running] == BWP_UPLINK_XPATH) {
            break;
        }
        k_running++;
    }

    if(k_running >= MAX_XPATH_ENTRIES) {
        log_error("BWP_UPLINK_XPATH not found among running xpaths");
        goto failure;
    }

    int start_k_running = k_running;
    int stop_k_running = k_running;
    while(xpath_running[stop_k_running] && strstr(xpath_running[stop_k_running], BWP_UPLINK_XPATH) == xpath_running[stop_k_running]) {
        stop_k_running++;
    }

    rc = sr_delete_item(netconf_session_running, BWP_UPLINK_XPATH, SR_EDIT_STRICT);
    if(rc != SR_ERR_OK) {
        log_error("sr_delete_item failure");
        goto failure;
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    for (int i = start_k_running; i < stop_k_running; i++) {
        free(values_running[i]);
        free(xpath_running[i]);
        values_running[i] = 0;
        xpath_running[i] = 0;
    }

    ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/_3gpp-nr-nrm-bwp:BWP[id='Uplink']", GNBDU_FUNCTION_XPATH);
    BWP_UPLINK_XPATH = xpath_running[k_running];
    k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/priorityLabel", BWP_UPLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[1].subCarrierSpacing);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/subCarrierSpacing", BWP_UPLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%s", "UL");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/bwpContext", BWP_UPLINK_XPATH);
        k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], (oai->bwp[1].isInitialBwp) ? "INITIAL" : "OTHER");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/isInitialBwp", BWP_UPLINK_XPATH);
        k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "NORMAL");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/cyclicPrefix", BWP_UPLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[1].startRB);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/startRB", BWP_UPLINK_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->bwp[1].numberOfRBs);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/numberOfRBs", BWP_UPLINK_XPATH);
        k_running++;

    for (int i = start_k_running; i < stop_k_running; i++) {
        if(xpath_running[i]) {
            log("[runn] populating %s with %s.. ", xpath_running[i], values_running[i]);
            rc = sr_set_item_str(netconf_session_running, xpath_running[i], values_running[i], 0, 0);
            if(rc != SR_ERR_OK) {
                log_error("sr_set_item_str failed");
                goto failure;
            }
        }
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    rc = netconf_data_register_callbacks();
    if(rc != 0) {
        log_error("netconf_data_register_callbacks");
        goto failure;
    }

    return 0;

failure:
    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    return 1;
}

int netconf_data_update_nrcelldu(const oai_data_t *oai) {
    int rc = 0;

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    if(oai == 0) {
        log_error("oai is null");
        goto failure;
    }

    if(NRCELLDU_XPATH == 0) {
        log_error("NRCELLDU_XPATH is null");
        goto failure;
    }

    // find k
    int k_running = 0;
    while(k_running < MAX_XPATH_ENTRIES) {
        if(xpath_running[k_running] == NRCELLDU_XPATH) {
            break;
        }
        k_running++;
    }

    if(k_running >= MAX_XPATH_ENTRIES) {
        log_error("NRCELLDU_XPATH not found among running xpaths");
        goto failure;
    }

    int start_k_running = k_running;
    int stop_k_running = k_running;
    while((xpath_running[stop_k_running]) && (strstr(xpath_running[stop_k_running], NRCELLDU_XPATH) == xpath_running[stop_k_running])) {
        stop_k_running++;
    }

    rc = sr_delete_item(netconf_session_running, NRCELLDU_XPATH, SR_EDIT_STRICT);
    if(rc != SR_ERR_OK) {
        log_error("sr_delete_item failure");
        goto failure;
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    for (int i = start_k_running; i < stop_k_running; i++) {
        free(values_running[i]);
        free(xpath_running[i]);
        values_running[i] = 0;
        xpath_running[i] = 0;
    }

    ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/_3gpp-nr-nrm-nrcelldu:NRCellDU[id='ManagedElement=%s,GNBDUFunction=%d,NRCellDu=0']", GNBDU_FUNCTION_XPATH, netconf_config->info.node_id, netconf_config->info.gnb_du_id);
    NRCELLDU_XPATH = xpath_running[k_running];
    k_running++;

        STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/priorityLabel", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", netconf_config->info.cell_local_id);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/cellLocalId", NRCELLDU_XPATH);
        k_running++;

        char sdHex[9];
        sprintf(sdHex, "%06x", oai->nrcelldu.sd);

        sdHex[8] = 0;
        sdHex[7] = sdHex[5];
        sdHex[6] = sdHex[4];
        sdHex[5] = ':';
        sdHex[4] = sdHex[3];
        sdHex[3] = sdHex[2];
        sdHex[2] = ':';

        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/pLMNInfoList[mcc='%s'][mnc='%s'][sd='%s'][sst='%d']", NRCELLDU_XPATH, oai->nrcelldu.mcc, oai->nrcelldu.mnc, sdHex, oai->nrcelldu.sst);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/nPNIdentityList[idx='%d']", NRCELLDU_XPATH, 0);
        NPNIDENTITYLIST_XPATH = xpath_running[k_running];
        k_running++;

            ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/plmnid[mcc='%s'][mnc='%s']", NPNIDENTITYLIST_XPATH, oai->nrcelldu.mcc, oai->nrcelldu.mnc);
            k_running++;

            STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
            ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/cAGIdList", NPNIDENTITYLIST_XPATH);
            k_running++;

            STRDUP_OR_FAIL(goto failure, values_running[k_running], "1");
            ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/nIDList", NPNIDENTITYLIST_XPATH);
            k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.nRPCI);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/nRPCI", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.arfcnDL);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/arfcnDL", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.arfcnUL);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/arfcnUL", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.bSChannelBwDL);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/bSChannelBwDL", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.bSChannelBwUL);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/bSChannelBwUL", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "2023-06-06T00:00:00Z");   //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringStartTime", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "2023-06-06T00:00:00Z");   //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringStopTime", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", 1);  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringWindowDuration", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", 1);  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringWindowStartingOffset", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", 1);  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringWindowPeriodicity", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", 1);  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringOccasionInterval", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", 1);  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/rimRSMonitoringOccasionStartingOffset", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.ssbFrequency);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/ssbFrequency", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.ssbPeriodicity);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/ssbPeriodicity", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.ssbSubCarrierSpacing);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/ssbSubCarrierSpacing", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.ssbOffset);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/ssbOffset", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "%d", oai->nrcelldu.ssbDuration);
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/ssbDuration", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "Tuf=Jy,H:u=|");  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/nRSectorCarrierRef", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "Tuf=Jy,H:u=|");  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/victimSetRef", NRCELLDU_XPATH);
        k_running++;

        ASPRINTF_OR_FAIL(goto failure, &values_running[k_running], "Tuf=Jy,H:u=|");  //checkAL
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/aggressorSetRef", NRCELLDU_XPATH);
        k_running++;

    for (int i = start_k_running; i < stop_k_running; i++) {
        if(xpath_running[i]) {
            log("[runn] populating %s with %s.. ", xpath_running[i], values_running[i]);
            rc = sr_set_item_str(netconf_session_running, xpath_running[i], values_running[i], 0, 0);
            if(rc != SR_ERR_OK) {
                log_error("sr_set_item_str failed");
                goto failure;
            }
        }
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    rc = netconf_data_register_callbacks();
    if(rc != 0) {
        log_error("netconf_data_register_callbacks");
        goto failure;
    }

    return 0;

failure:
    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    return 1;
}

int netconf_data_update_alarm(const alarm_t *alarm, int notification_id) {
    int rc = 0;
    char *now = get_netconf_timestamp();
    if(now == 0) {
        log_error("get_netconf_timestamp() error");
        goto failure;
    }

    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    if(alarm == 0) {
        log_error("alarm is null");
        goto failure;
    }

    alarm_t **alarms = (alarm_t **)netconf_alarms;
    int i = 0;
    while(*alarms) {
        if(strcmp(alarm->alarm, (*alarms)->alarm) == 0) {
            break;
        }

        alarms++;
        i++;
    }

    if(*alarms == 0) {
        log_error("alarm not found in list");
        goto failure;
    }

    if(ALARM_XPATH[i] == 0) {
        log_error("ALARM_XPATH not found");
        goto failure;
    }

    // find k_running
    int k_running = 0;
    while(k_running < MAX_XPATH_ENTRIES) {
        if(xpath_running[k_running] == ALARM_XPATH[i]) {
            break;
        }
        k_running++;
    }

    if(k_running >= MAX_XPATH_ENTRIES) {
        log_error("ALARM_XPATH[i] not found among running xpaths");
        goto failure;
    }

    int start_k_running = k_running;
    int stop_k_running = k_running;
    while(xpath_running[stop_k_running] && strstr(xpath_running[stop_k_running], ALARM_XPATH[i]) == xpath_running[stop_k_running]) {
        stop_k_running++;
    }

    rc = sr_delete_item(netconf_session_running, ALARM_XPATH[i], SR_EDIT_STRICT);
    if(rc != SR_ERR_OK) {
        log_error("sr_delete_item failure");
        goto failure;
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    for (int i = start_k_running; i < stop_k_running; i++) {
        free(values_running[i]);
        free(xpath_running[i]);
        values_running[i] = 0;
        xpath_running[i] = 0;
    }

    ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/attributes/alarmRecords[alarmId='%s-%s']", ALARMLIST_XPATH, alarm->object_instance, alarm->alarm);
    ALARM_XPATH[i] = xpath_running[k_running];
    k_running++;

        alarm_severity_t severity = ALARM_SEVERITY_CLEARED;
        if(alarm->state != ALARM_STATE_CLEARED) {
            severity = alarm->severity;
        }

        STRDUP_OR_FAIL(goto failure, values_running[k_running], alarm_severity_to_str(severity));
        ASPRINTF_OR_FAIL(goto failure, &xpath_running[k_running], "%s/perceivedSeverity", ALARM_XPATH[i]);
        k_running++;

    stop_k_running = k_running;

    // find k_operational
    int k_operational = 0;
    while(k_operational < MAX_XPATH_ENTRIES) {
        if(xpath_operational[k_operational] == ALARM_XPATH_OPER[i]) {
            break;
        }
        k_operational++;
    }

    if(k_operational >= MAX_XPATH_ENTRIES) {
        log_error("ALARM_XPATH_OPER[i] not found among operational xpaths");
        goto failure;
    }

    int start_k_operational = k_operational;
    int stop_k_operational = k_operational;
    while(xpath_operational[stop_k_operational] && strstr(xpath_operational[stop_k_operational], ALARM_XPATH_OPER[i]) == xpath_operational[stop_k_operational]) {
        stop_k_operational++;
    }

    for (int i = start_k_operational; i < stop_k_operational; i++) {
        free(values_operational[i]);
        free(xpath_operational[i]);
        values_operational[i] = 0;
        xpath_operational[i] = 0;
    }

    ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/attributes/alarmRecords[alarmId='%s-%s']", ALARMLIST_XPATH, alarm->object_instance, alarm->alarm);
    ALARM_XPATH_OPER[i] = xpath_operational[k_operational];
    k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], alarm->object_instance);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/objectInstance", ALARM_XPATH_OPER[i]);
        k_operational++;

        ASPRINTF_OR_FAIL(goto failure, &values_operational[k_operational], "%d", notification_id);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/notificationId", ALARM_XPATH_OPER[i]);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], alarm_type_to_str(alarm->type));
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/alarmType", ALARM_XPATH_OPER[i]);
        k_operational++;

        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], "unset");
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/probableCause", ALARM_XPATH_OPER[i]);
        k_operational++;

        // alarmChangedTime - not set until data is available
        STRDUP_OR_FAIL(goto failure, values_operational[k_operational], now);
        ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/alarmChangedTime", ALARM_XPATH_OPER[i]);
        k_operational++;

        if(alarm->state == ALARM_STATE_CLEARED) {
            // alarmRaisedTime - not set until data is available
            k_operational++;

            // alarmClearedTime - not set until data is available
            STRDUP_OR_FAIL(goto failure, values_operational[k_operational], now);
            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/alarmClearedTime", ALARM_XPATH_OPER[i]);
            k_operational++;
        }
        else {
            // alarmRaisedTime - not set until data is available
            STRDUP_OR_FAIL(goto failure, values_operational[k_operational], now);
            ASPRINTF_OR_FAIL(goto failure, &xpath_operational[k_operational], "%s/alarmRaisedTime", ALARM_XPATH_OPER[i]);
            k_operational++;

            // alarmClearedTime - not set until data is available
            k_operational++;
        }

    stop_k_operational = k_operational;




    for (int i = start_k_running; i < stop_k_running; i++) {
        if(xpath_running[i]) {
            log("[runn] populating %s with %s.. ", xpath_running[i], values_running[i]);
            rc = sr_set_item_str(netconf_session_running, xpath_running[i], values_running[i], 0, 0);
            if(rc != SR_ERR_OK) {
                log_error("sr_set_item_str failed");
                goto failure;
            }
        }
    }

    rc = sr_apply_changes(netconf_session_running, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    for (int i = start_k_operational; i < stop_k_operational; i++) {
        if(xpath_operational[i]) {
            log("[oper] populating %s with %s.. ", xpath_operational[i], values_operational[i]);
            rc = sr_set_item_str(netconf_session_operational, xpath_operational[i], values_operational[i], 0, 0);
            if(rc != SR_ERR_OK) {
                log_error("sr_set_item_str failed");
                goto failure;
            }
        }
    }

    rc = sr_apply_changes(netconf_session_operational, 0);
    if(rc != SR_ERR_OK) {
        log_error("sr_apply_changes failed");
        goto failure;
    }

    rc = netconf_data_register_callbacks();
    if(rc != 0) {
        log_error("netconf_data_register_callbacks");
        goto failure;
    }

    free(now);

    return 0;

failure:
    rc = netconf_data_unregister_callbacks();
    if(rc != 0) {
        log_error("netconf_data_unregister_callbacks");
        goto failure;
    }

    free(now);

    return 1;
}


static int netconf_data_register_callbacks() {
    if(MANAGED_ELEMENT_XPATH == 0) {
        log_error("MANAGED_ELEMENT_XPATH is null")
        goto failed;
    }

    if(netconf_data_subscription) {
        log_error("already subscribed")
        goto failed;
    }

    int rc = sr_module_change_subscribe(netconf_session_running, "_3gpp-common-managed-element", MANAGED_ELEMENT_XPATH, netconf_data_edit_callback, NULL, 0, 0, &netconf_data_subscription);
    if (rc != SR_ERR_OK) {
        log_error("sr_module_change_subscribe() failed");
        goto failed;
    }

    return 0;
failed:
    sr_unsubscribe(netconf_data_subscription);

    return 1;
}

static int netconf_data_unregister_callbacks() {
    if(netconf_data_subscription) {
        sr_unsubscribe(netconf_data_subscription);
        netconf_data_subscription = 0;
    }

    return 0;
}

static int netconf_data_edit_callback(sr_session_ctx_t *session, uint32_t sub_id, const char *module_name, const char *xpath_running, sr_event_t event, uint32_t request_id, void *private_data) {
    (void)sub_id;
    (void)request_id;
    (void)private_data;

    int rc = SR_ERR_OK;

    sr_change_iter_t *it = 0;
    sr_change_oper_t oper;
    sr_val_t *old_value = 0;
    sr_val_t *new_value = 0;

    char *change_path = 0;

    if(xpath_running) {
        asprintf(&change_path, "%s//.", xpath_running);
    }
    else {
        asprintf(&change_path, "/%s:*//.", module_name);
    }


    if(event == SR_EV_CHANGE) {
        rc = sr_get_changes_iter(session, change_path, &it);
        if (rc != SR_ERR_OK) {
            log_error("sr_get_changes_iter() failed");
            goto failed;
        }

        int invalidEdit = 0;
        char *invalidEditReason = 0;
        int bSChannelBwDL = -1;
        int bSChannelBwUL = -1;
        int granularityPeriod = -1;
        int fileReportingPeriod = -1;



        int count = 0;
        while(performanceMetricsNames[count]!=NULL){
            count++;
        }

        while ((rc = sr_get_change_next(session, it, &oper, &old_value, &new_value)) == SR_ERR_OK) {


            // here we can develop more complete xpath instead of "bSChannelBwDL" if needed


            if(oper == SR_OP_MODIFIED){
                if(strstr(new_value->xpath, "bSChannelBwDL")) {
                    bSChannelBwDL = new_value->data.uint16_val;
                }
                else if(strstr(new_value->xpath, "bSChannelBwUL")) {
                    bSChannelBwUL = new_value->data.uint16_val;
                }
                else if(strstr(new_value->xpath, "granularityPeriod")){
                    granularityPeriod = new_value->data.uint16_val;
                }
                else if(strstr(new_value->xpath, "fileReportingPeriod")){
                    fileReportingPeriod = new_value->data.uint16_val;
                }
            }
            else if(oper == SR_OP_CREATED){
                if(strstr(new_value->xpath, "performanceMetrics")){
                    if(count<MAXMETRICS){
                        performanceMetricsNames[count] = strdup(new_value->data.string_val);
                        count++;
                    }
                }
            }
            else if(oper == SR_OP_DELETED){
                if(strstr(old_value->xpath, "performanceMetrics")){
                    char *deleted_metric = old_value->data.string_val;
                    for(int i=0; i<count; i++){
                        if(strcmp(performanceMetricsNames[i], deleted_metric) == 0){
                            for(int j=i; j<count-1; j++){
                                performanceMetricsNames[j] = performanceMetricsNames[j+1];
                            }
                            performanceMetricsNames[count-1]=NULL;
                            break;
                        }
                    }
                }
                else if(strstr(old_value->xpath, "granularityPeriod")){
                    granularityPeriod = old_value->data.uint16_val;
                }
                else if(strstr(old_value->xpath, "fileReportingPeriod")){
                    fileReportingPeriod = old_value->data.uint16_val;
                }
            }
            else {
                invalidEdit = 1;
                invalidEditReason = strdup(new_value->xpath);
            }

            if(old_value){
                sr_free_val(old_value);
                old_value = 0;
            }
            if(new_value){
                sr_free_val(new_value);
                new_value = 0;
            }



checkInvalidEdit:
            if(invalidEdit) {
                break;
            }
        }

        if(invalidEdit) {
            log_error("invalid edit data detected: %s", invalidEditReason);
            free(invalidEditReason);
            goto failed_validation;
        }

        if((bSChannelBwDL != -1) || (bSChannelBwUL != -1)) {
            if(bSChannelBwDL != bSChannelBwUL) {
                log_error("bSChannelBwDL (%d) != bSChannelBwUL (%d)", bSChannelBwDL, bSChannelBwUL);
                goto failed_validation;
            }
            else {
                // send command
                int rc = telnet_change_bandwidth(bSChannelBwDL);
                if(rc != 0) {
                    log_error("telnet_change_bandwidth failed");
                    goto failed_validation;
                }
            }
        }

        sr_free_change_iter(it);
        it = 0;
    }

    free(change_path);
    if(it) {
        sr_free_change_iter(it);
    }
    if(old_value) {
        sr_free_val(old_value);
    }
    if(new_value) {
        sr_free_val(new_value);
    }

    return SR_ERR_OK;

failed:
    free(change_path);
    if(it) {
        sr_free_change_iter(it);
    }
    if(old_value) {
        sr_free_val(old_value);
    }
    if(new_value) {
        sr_free_val(new_value);
    }


    return SR_ERR_INTERNAL;

failed_validation:
    free(change_path);
    if(it) {
        sr_free_change_iter(it);
    }
    if(old_value) {
        sr_free_val(old_value);
    }
    if(new_value) {
        sr_free_val(new_value);
    }

    return SR_ERR_VALIDATION_FAILED;
}

