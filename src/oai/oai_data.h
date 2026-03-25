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

#pragma once

#include <stdint.h>
#include "node_type.h"

typedef struct oai_nrsectcarr_data {
    char *txDirection;
    int configuredMaxTxPower;
    int configuredMaxTxEIRP;
    int arfcnDL;
    int arfcnUL;
    int bSChannelBwDL;
    int bSChannelBwUL;
    char *sectorEquipmentFunctionRef;
}oai_nrsectcarr_data_t;

typedef struct oai_ues_thp {
    int rnti;
    int dl;
    int ul;
} oai_ues_thp_t;

typedef struct oai_additional_data {
    char *frameType;
    int bandNumber;
    int numUes;
    int *ues;
    int load;
    oai_ues_thp_t *ues_thp;
    oai_ues_thp_t *ues_thp_unres;
    int PdcpSduVolumeUl;
    int PdcpSduVolumeDl;
    int PdcpPduVolumeUl;
    int PdcpPduVolumeDl;
    int packetDropRateDl;
} oai_additional_data_t;

typedef struct oai_config_data {
    int gnbId;
    char *gnbName;
    char *flexricName;
    char *vendor;
    int gnb_cu_Id;
    int flexricId;
} oai_device_data_t;

typedef struct oai_bwp_data {
    int isInitialBwp;
    int numberOfRBs;
    int startRB;
    int subCarrierSpacing;
} oai_bwp_data_t;

typedef struct oai_nrcelldu_data {
    int ssbFrequency;
    int arfcnDL;
    int bSChannelBwDL;
    int arfcnUL;
    int bSChannelBwUL;
    int nRPCI;
    int nRTAC;
    int ssbSubCarrierSpacing;
    int ssbOffset;
    int ssbPeriodicity;
    int ssbDuration;

    char* mcc;
    char* mnc;
    uint32_t sd;
    uint32_t sst;
} oai_nrcelldu_data_t;

typedef struct oai_nrfreqrel_data {
    uint8_t tReselectionNRSfHigh;
    uint32_t tReselectionNR;
    uint8_t tReselectionNRSfMedium;
    char *nRFrequencyRef;
    uint8_t cellReselectionSubPriority;
    uint32_t cellReselectionPriority;
    uint8_t qOffsetFreq;
    uint32_t threshXLowP;
    uint32_t threshXLowQ;
    uint32_t threshXHighQ;
    uint32_t threshXHighP;
    int32_t qQualMin;
    int32_t qRxLevMin;
} oai_nrfreqrel_data_t;

typedef struct oai_nrcellcu_data{
    int cellLocalId;
    char *mcc;
    char *mnc;
    uint32_t sst;
    uint32_t sd;
}oai_nrcellcu_data_t;


typedef struct oai_data {
    oai_bwp_data_t bwp[2];
    oai_nrcelldu_data_t nrcelldu;
    oai_device_data_t device_data;
    oai_additional_data_t additional_data;
    int num_nrcellcu;
    oai_nrcellcu_data_t *nrcellcu;
    oai_nrsectcarr_data_t nrsectcarr;
    oai_nrfreqrel_data_t nrfreqrel;
} oai_data_t;

oai_data_t *oai_data_parse_json(const char *json, node_type_t nodeType);
void oai_data_print(const oai_data_t *data);
void oai_data_free(oai_data_t *data);
