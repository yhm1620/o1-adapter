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

#include "oai_data.h"
#include "common/log.h"
#include <cjson/cJSON.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define JSON_GET_NUMBER(ACTION, OBJ, PATH, VAR) \
  do { \
    cJSON *object = cJSON_GetObjectItem(OBJ, PATH); \
    if (object == 0) { \
      log_error("not found: " PATH); \
      ACTION; \
    } \
    if (!cJSON_IsNumber(object)) { \
        log_error("failed type: " PATH); \
        ACTION; \
    } \
    VAR = object->valueint; \
  } while (0)

#define JSON_GET_STRING(ACTION, OBJ, PATH, VAR) \
    do { \
        cJSON *object = cJSON_GetObjectItem(OBJ, PATH); \
        if(object == 0) { \
            log_error("not found: " PATH); \
            ACTION; \
        } \
        if(!cJSON_IsString(object)) { \
            log_error("failed type: " PATH); \
            ACTION; \
        } \
        VAR = strdup(object->valuestring); \
    } while (0)

bool oai_data_parse_cucp_json(cJSON *obj, oai_data_t *data) {

    cJSON *nrcellcu = cJSON_GetObjectItem(obj, "NRCELLCU");
    if (nrcellcu == 0) {
        log_error("not found: NRCELLCU");
        return false;
    }
    if (!cJSON_IsArray(nrcellcu)) {
        log_error("NRCELLCU not array");
        return false;
    }

    int n = cJSON_GetArraySize(nrcellcu);
    data->num_nrcellcu = n;
    data->nrcellcu = calloc(n, sizeof(*data->nrcellcu));
    if (!data->nrcellcu) {
      log_error("cannot allocate nrcellcu");
      return false;
    }

    for (int i = 0; i < n; ++i) {
        cJSON *cell = cJSON_GetArrayItem(nrcellcu, i);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:cellLocalId", data->nrcellcu[i].cellLocalId);
        JSON_GET_STRING(return false, cell, "nrcellcu3gpp:mcc", data->nrcellcu[i].mcc);
        JSON_GET_STRING(return false, cell, "nrcellcu3gpp:mnc", data->nrcellcu[i].mnc);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:sst", data->nrcellcu[i].sst);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:sd", data->nrcellcu[i].sd);
    }

    return true;
}

bool oai_data_parse_cuup_json(cJSON *obj, oai_data_t *data) {

    cJSON *nrcellcu = cJSON_GetObjectItem(obj, "NRCELLCU");
    if (nrcellcu == 0) {
        log_error("not found: NRCELLCU");
        return false;
    }
    if (!cJSON_IsArray(nrcellcu)) {
        log_error("NRCELLCU not array");
        return false;
    }

    int n = cJSON_GetArraySize(nrcellcu);
    data->num_nrcellcu = n;
    data->nrcellcu = calloc(n, sizeof(*data->nrcellcu));
    if (!data->nrcellcu) {
      log_error("cannot allocate nrcellcu");
      return false;
    }

    for (int i = 0; i < n; ++i) {
        cJSON *cell = cJSON_GetArrayItem(nrcellcu, i);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:cellLocalId", data->nrcellcu[i].cellLocalId);
        JSON_GET_STRING(return false, cell, "nrcellcu3gpp:mcc", data->nrcellcu[i].mcc);
        JSON_GET_STRING(return false, cell, "nrcellcu3gpp:mnc", data->nrcellcu[i].mnc);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:sst", data->nrcellcu[i].sst);
        JSON_GET_NUMBER(return false, cell, "nrcellcu3gpp:sd", data->nrcellcu[i].sd);
    }

    cJSON *device = cJSON_GetObjectItem(obj, "device");
    if (device == 0) {
        log_error("not found: device");
        return false;
    }
    JSON_GET_NUMBER(return false, device, "gNBId", data->device_data.gnbId);
    JSON_GET_STRING(return false, device, "gnbName", data->device_data.gnbName);
    JSON_GET_STRING(return false, device, "vendor", data->device_data.vendor);

    cJSON *additional = cJSON_GetObjectItem(obj, "O1-Operational");
    if(additional == 0) {
        log_error("not found: O1-Operational");
        return false;
    }
    JSON_GET_NUMBER(return false, additional, "PdcpSduVolumeUl", data->additional_data.PdcpSduVolumeUl);
    JSON_GET_NUMBER(return false, additional, "PdcpSduVolumeDl", data->additional_data.PdcpSduVolumeDl);
    JSON_GET_NUMBER(return false, additional, "PdcpPduVolumeUl", data->additional_data.PdcpPduVolumeUl);
    JSON_GET_NUMBER(return false, additional, "PdcpPduVolumeDl", data->additional_data.PdcpPduVolumeDl);

    return true;
}

bool oai_data_parse_flexric_json(cJSON *obj, oai_data_t *data) {
    return 1;
}

bool oai_data_parse_du_json(cJSON *o1, oai_data_t *data, cJSON *object, cJSON *cjson) {
    cJSON *bwp = cJSON_GetObjectItem(o1, "BWP");
        if(bwp == 0) {
            log_error("not found: BWP");
            return false;
        }

        {
            cJSON *bwp_dl = cJSON_GetObjectItem(bwp, "dl");
            if(bwp_dl == 0) {
                log_error("not found: dl");
                return false;
            }

            if(!cJSON_IsArray(bwp_dl)) {
                log_error("bwp_dl not array");
                return false;
            }

            cJSON *bwpElement = cJSON_GetArrayItem(bwp_dl, 0);

            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:isInitialBwp");
            if(object == 0) {
                log_error("not found: bwp3gpp:isInitialBwp");
                return false;
            }
            if(!cJSON_IsBool(object)) {
                log_error("failed type: bwp3gpp:isInitialBwp");
                return false;
            }
            data->bwp[0].isInitialBwp = cJSON_IsTrue(object);


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:numberOfRBs");
            if(object == 0) {
                log_error("not found: bwp3gpp:numberOfRBs");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:numberOfRBs");
                return false;
            }
            data->bwp[0].numberOfRBs = object->valueint;


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:startRB");
            if(object == 0) {
                log_error("not found: bwp3gpp:startRB");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:startRB");
                return false;
            }
            data->bwp[0].startRB = object->valueint;


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:subCarrierSpacing");
            if(object == 0) {
                log_error("not found: bwp3gpp:subCarrierSpacing");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:subCarrierSpacing");
                return false;
            }
            switch(object->valueint) {
                case 0:
                    data->bwp[0].subCarrierSpacing = 15;
                    break;

                case 1:
                    data->bwp[0].subCarrierSpacing = 30;
                    break;

                case 2:
                    data->bwp[0].subCarrierSpacing = 60;
                    break;

                case 3:
                    data->bwp[0].subCarrierSpacing = 120;
                    break;

                default:
                    data->bwp[0].subCarrierSpacing = object->valueint;
            }
        }

        {
            cJSON *bwp_ul = cJSON_GetObjectItem(bwp, "ul");
            if(bwp_ul == 0) {
                log_error("not found: ul");
                return false;
            }

            if(!cJSON_IsArray(bwp_ul)) {
                log_error("bwp_ul not array");
                return false;
            }

            cJSON *bwpElement = cJSON_GetArrayItem(bwp_ul, 0);

            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:isInitialBwp");
            if(object == 0) {
                log_error("not found: bwp3gpp:isInitialBwp");
                return false;
            }
            if(!cJSON_IsBool(object)) {
                log_error("failed type: bwp3gpp:isInitialBwp");
                return false;
            }
            data->bwp[1].isInitialBwp = cJSON_IsTrue(object);


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:numberOfRBs");
            if(object == 0) {
                log_error("not found: bwp3gpp:numberOfRBs");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:numberOfRBs");
                return false;
            }
            data->bwp[1].numberOfRBs = object->valueint;


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:startRB");
            if(object == 0) {
                log_error("not found: bwp3gpp:startRB");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:startRB");
                return false;
            }
            data->bwp[1].startRB = object->valueint;


            object = cJSON_GetObjectItem(bwpElement, "bwp3gpp:subCarrierSpacing");
            if(object == 0) {
                log_error("not found: bwp3gpp:subCarrierSpacing");
                return false;
            }
            if(!cJSON_IsNumber(object)) {
                log_error("failed type: bwp3gpp:subCarrierSpacing");
                return false;
            }
            switch(object->valueint) {
                case 0:
                    data->bwp[1].subCarrierSpacing = 15;
                    break;

                case 1:
                    data->bwp[1].subCarrierSpacing = 30;
                    break;

                case 2:
                    data->bwp[1].subCarrierSpacing = 60;
                    break;

                case 3:
                    data->bwp[1].subCarrierSpacing = 120;
                    break;

                default:
                    data->bwp[1].subCarrierSpacing = object->valueint;
            }
        }

        cJSON *nrcelldu = cJSON_GetObjectItem(o1, "NRCELLDU");
        if(nrcelldu == 0) {
            log_error("not found: NRCELLDU");
            return false;
        }

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:ssbFrequency");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:ssbFrequency");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:ssbFrequency");
            return false;
        }
        data->nrcelldu.ssbFrequency = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:arfcnDL");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:arfcnDL");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:arfcnDL");
            return false;
        }
        data->nrcelldu.arfcnDL = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:bSChannelBwDL");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:bSChannelBwDL");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:bSChannelBwDL");
            return false;
        }
        data->nrcelldu.bSChannelBwDL = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:arfcnUL");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:arfcnUL");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:arfcnUL");
            return false;
        }
        data->nrcelldu.arfcnUL = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:bSChannelBwUL");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:bSChannelBwUL");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:bSChannelBwUL");
            return false;
        }
        data->nrcelldu.bSChannelBwUL = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:nRPCI");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:nRPCI");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:nRPCI");
            return false;
        }
        data->nrcelldu.nRPCI = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:nRTAC");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:nRTAC");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:nRTAC");
            return false;
        }
        data->nrcelldu.nRTAC = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:mcc");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:mcc");
            return false;
        }
        if(!cJSON_IsString(object)) {
            log_error("failed type: nrcelldu3gpp:mcc");
            return false;
        }
        data->nrcelldu.mcc = strdup(object->valuestring);

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:mnc");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:mnc");
            return false;
        }
        if(!cJSON_IsString(object)) {
            log_error("failed type: nrcelldu3gpp:mnc");
            return false;
        }
        data->nrcelldu.mnc = strdup(object->valuestring);

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:sd");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:sd");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:sd");
            return false;
        }
        data->nrcelldu.sd = object->valueint;

        object = cJSON_GetObjectItem(nrcelldu, "nrcelldu3gpp:sst");
        if(object == 0) {
            log_error("not found: nrcelldu3gpp:sst");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: nrcelldu3gpp:sst");
            return false;
        }
        data->nrcelldu.sst = object->valueint;

        JSON_GET_NUMBER(return false, nrcelldu, "nrcelldu3gpp:ssbSubCarrierSpacing", data->nrcelldu.ssbSubCarrierSpacing);
        JSON_GET_NUMBER(return false, nrcelldu, "nrcelldu3gpp:ssbPeriodicity", data->nrcelldu.ssbPeriodicity);
        JSON_GET_NUMBER(return false, nrcelldu, "nrcelldu3gpp:ssbOffset", data->nrcelldu.ssbOffset);
        JSON_GET_NUMBER(return false, nrcelldu, "nrcelldu3gpp:ssbDuration", data->nrcelldu.ssbDuration);

        cJSON *additional = cJSON_GetObjectItem(cjson, "O1-Operational");
        if(additional == 0) {
            log_error("not found: O1-Operational");
            return false;
        }

        object = cJSON_GetObjectItem(additional, "frame-type");
        if(object == 0) {
            log_error("not found: frame-type");
            return false;
        }
        if(!cJSON_IsString(object)) {
            log_error("failed type: frame-type");
            return false;
        }
        data->additional_data.frameType = strdup(object->valuestring);

        object = cJSON_GetObjectItem(additional, "band-number");
        if(object == 0) {
            log_error("not found: band-number");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: band-number");
            return false;
        }
        data->additional_data.bandNumber = object->valueint;

        object = cJSON_GetObjectItem(additional, "ues");
        if(object == 0) {
            log_error("not found: ues");
            return false;
        }

        if(!cJSON_IsArray(object)) {
            log_error("not array: ues");
            return false;
        }

        data->additional_data.numUes = cJSON_GetArraySize(object);
        data->additional_data.ues = (int *)malloc(data->additional_data.numUes * sizeof(int));
        if(!data->additional_data.ues) {
            log_error("malloc failed: ues");
            return false;
        }
        for(int i = 0; i < data->additional_data.numUes; i++) {
            cJSON *ue = cJSON_GetArrayItem(object, i);
            if(ue == 0) {
                log_error("not found: ues[i]");
                return false;
            }
            if(!cJSON_IsNumber(ue)) {
                log_error("failed type: ues[i]");
                return false;
            }
            data->additional_data.ues[i] = ue->valueint;
        }

        object = cJSON_GetObjectItem(additional, "load");
        if(object == 0) {
            log_error("not found: load");
            return false;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: load");
            return false;
        }
        data->additional_data.load = object->valueint;

        object = cJSON_GetObjectItem(additional, "ues-thp");
        data->additional_data.ues_thp = (oai_ues_thp_t *)malloc(data->additional_data.numUes * sizeof(oai_ues_thp_t));
        data->additional_data.ues_thp_unres = (oai_ues_thp_t *)malloc(data->additional_data.numUes * sizeof(oai_ues_thp_t));
        if(!data->additional_data.ues_thp) {
            log_error("malloc failed: ues_thp");
            return false;
        }
        for(int i = 0; i < data->additional_data.numUes; i++) {
            cJSON *thpUe = cJSON_GetArrayItem(object, i);
            if(thpUe == 0) {
                log_error("not found: thpUe");
                return false;
            }

            cJSON *objectItem = cJSON_GetObjectItem(thpUe, "rnti");
            if(!cJSON_IsNumber(objectItem)) {
                log_error("failed type: rnti");
                return false;
            }
            data->additional_data.ues_thp[i].rnti = objectItem->valueint;

            objectItem = cJSON_GetObjectItem(thpUe, "dl");
            if(!cJSON_IsNumber(objectItem)) {
                log_error("failed type: dl");
                return false;
            }
            data->additional_data.ues_thp[i].dl = objectItem->valueint;

            objectItem = cJSON_GetObjectItem(thpUe, "ul");
            if(!cJSON_IsNumber(objectItem)) {
                log_error("failed type: ul");
                return false;
            }
            data->additional_data.ues_thp[i].ul = objectItem->valueint;

            objectItem = cJSON_GetObjectItem(thpUe, "unres_ul");
            if(!cJSON_IsNumber(objectItem)) {
                log_error("failed type: ul");
                return false;
            }
            data->additional_data.ues_thp_unres[i].ul = objectItem->valueint;

            objectItem = cJSON_GetObjectItem(thpUe, "unres_dl");
            if(!cJSON_IsNumber(objectItem)) {
                log_error("failed type: dl");
                return false;
            }
            data->additional_data.ues_thp_unres[i].dl = objectItem->valueint;
        }

        object = cJSON_GetObjectItem(additional, "RlcPacketDropRateDl");
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: RlcPacketDropRateDl");
            return false;
        }
        data->additional_data.packetDropRateDl = object->valueint;

    return true;
}


oai_data_t *oai_data_parse_json(const char *json, node_type_t nt) {
    cJSON *cjson = 0;

    oai_data_t *data = (oai_data_t *)malloc(sizeof(oai_data_t));
    if(data == 0) {
        log_error("oai_data_t malloc failed");
        goto failed;
    }

    memset(data, 0, sizeof(oai_data_t));

    cJSON *object;

    cjson = cJSON_Parse(json);
    if(cjson == 0) {
        log_error("cJSON parse failed");
        goto failed;
    }

    cJSON *o1 = cJSON_GetObjectItem(cjson, "o1-config");
    if(o1 == 0) {
        log_error("not found: o1-config");
        goto failed;
    }

    cJSON *device = cJSON_GetObjectItem(o1, "device");
    if(device == 0) {
        log_error("not found: device");
        goto failed;
    }

    if(!NODE_HAS_FLEXRIC(nt)){
        object = cJSON_GetObjectItem(device, "gnbId");
        if(object == 0) {
            log_error("not found: gnbId");
            goto failed;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: gnbId");
            goto failed;
        }
        data->device_data.gnbId = object->valueint;

        object = cJSON_GetObjectItem(device, "gnbName");
        if(object == 0) {
            log_error("not found: gnbName");
            goto failed;
        }
        if(!cJSON_IsString(object)) {
            log_error("failed type: gnbName");
            goto failed;
        }
        data->device_data.gnbName = strdup(object->valuestring);
    } else {
        object = cJSON_GetObjectItem(device, "flexricId");
        if(object == 0) {
            log_error("not found: flexricId");
            goto failed;
        }
        if(!cJSON_IsNumber(object)) {
            log_error("failed type: flexricId");
            goto failed;
        }
        data->device_data.gnbId = object->valueint;

        object = cJSON_GetObjectItem(device, "flexricName");
        if(object == 0) {
            log_error("not found: flexricName");
            goto failed;
        }
        if(!cJSON_IsString(object)) {
            log_error("failed type: flexricName");
            goto failed;
        }
        data->device_data.gnbName = strdup(object->valuestring);
    }

    object = cJSON_GetObjectItem(device, "vendor");
    if(object == 0) {
        log_error("not found: vendor");
        goto failed;
    }
    if(!cJSON_IsString(object)) {
        log_error("failed type: vendor");
        goto failed;
    }
    data->device_data.vendor = strdup(object->valuestring);


    if (NODE_HAS_DU(nt)) { //TODO
        if (!oai_data_parse_du_json(o1, data, object, cjson)) {
            log_error("error in oai_data_parse_cucp_json()");
            goto failed;
        }
    }

    if (NODE_HAS_CUCP(nt)) {
        if (!oai_data_parse_cucp_json(o1, data)) {
            log_error("error in oai_data_parse_cucp_json()");
            goto failed;
        }
    }

    if (NODE_HAS_CUUP(nt)) {
        if (!oai_data_parse_cuup_json(o1, data)) {
            log_error("error in oai_data_parse_cuup_json()");
            goto failed;
        }
    }

    if (NODE_HAS_FLEXRIC(nt)) {
        if (!oai_data_parse_flexric_json(o1, data)) {
            log_error("error in oai_data_parse_flexric_json()");
            goto failed;
        }
    }

    cJSON_Delete(cjson);
    return data;

failed:
    oai_data_free(data);
    cJSON_Delete(cjson);

    return 0;
}

void oai_data_print(const oai_data_t *data) {
    log("==========================\n");
    log("BWP[Downlink].isInitialBwp: %d\n", data->bwp[0].isInitialBwp);
    log("BWP[Downlink].numberOfRBs: %d\n", data->bwp[0].numberOfRBs);
    log("BWP[Downlink].startRB: %d\n", data->bwp[0].startRB);
    log("BWP[Downlink].subCarrierSpacing: %d\n", data->bwp[0].subCarrierSpacing);
    log("\n");
    log("BWP[Uplink].isInitialBwp: %d\n", data->bwp[1].isInitialBwp);
    log("BWP[Uplink].numberOfRBs: %d\n", data->bwp[1].numberOfRBs);
    log("BWP[Uplink].startRB: %d\n", data->bwp[1].startRB);
    log("BWP[Uplink].subCarrierSpacing: %d\n", data->bwp[1].subCarrierSpacing);
    log("\n");
    log("NRCELLDU.ssbFrequency: %d\n", data->nrcelldu.ssbFrequency);
    log("NRCELLDU.arfcnDL: %d\n", data->nrcelldu.arfcnDL);
    log("NRCELLDU.bSChannelBwDL: %d\n", data->nrcelldu.bSChannelBwDL);
    log("NRCELLDU.arfcnUL: %d\n", data->nrcelldu.arfcnUL);
    log("NRCELLDU.bSChannelBwUL: %d\n", data->nrcelldu.bSChannelBwUL);
    log("NRCELLDU.nRPCI: %d\n", data->nrcelldu.nRPCI);
    log("NRCELLDU.nRTAC: %d\n", data->nrcelldu.nRTAC);
    log("NRCELLDU.ssbSubCarrierSpacing: %d\n", data->nrcelldu.ssbSubCarrierSpacing);
    log("NRCELLDU.ssbPeriodicity: %d\n", data->nrcelldu.ssbPeriodicity);
    log("NRCELLDU.ssbOffset: %d\n", data->nrcelldu.ssbOffset);
    log("NRCELLDU.ssbDuration: %d\n", data->nrcelldu.ssbDuration);
    log("\n");
    log("NRCELLDU.mcc: %s\n", data->nrcelldu.mcc);
    log("NRCELLDU.mnc: %s\n", data->nrcelldu.mnc);
    log("NRCELLDU.sd: %d\n", data->nrcelldu.sd);
    log("NRCELLDU.sst: %d\n", data->nrcelldu.sst);
    log("\n");
    log("DEVICE.gnbId: %d\n", data->device_data.gnbId);
    log("DEVICE.gnbName: %s\n", data->device_data.gnbName);
    log("DEVICE.vendor: %s\n", data->device_data.vendor);
    log("\n");

    for (int i = 0; i < data->num_nrcellcu; ++i) {
        log("NRCELLCU[%d].cellLocalId: %d\n", i, data->nrcellcu[i].cellLocalId);
        log("NRCELLCU[%d].mcc: %s\n", i, data->nrcellcu[i].mcc);
        log("NRCELLCU[%d].mnc: %s\n", i, data->nrcellcu[i].mnc);
        log("NRCELLCU[%d].sst: %d\n", i, data->nrcellcu[i].sst);
        log("NRCELLCU[%d].sd: %d\n", i, data->nrcellcu[i].sd);
    }
    log("\n");

    log("\n");
    log("ADDITIONAL.frameType: %s\n", data->additional_data.frameType);
    log("ADDITIONAL.bandNumber: %d\n", data->additional_data.bandNumber);
    log("ADDITIONAL.UEs[%d]: \n", data->additional_data.numUes);
    for(int i = 0; i < data->additional_data.numUes; i++) {
        log(" - [%d]: %d\n", i, data->additional_data.ues[i]);
    }
    log("ADDITIONAL.load: %d\n", data->additional_data.load);
    log("ADDITIONAL.UEs-THP[%d]: \n", data->additional_data.numUes);
    for(int i = 0; i < data->additional_data.numUes; i++) {
        log(" - rnti[%d]: %d\n", i, data->additional_data.ues_thp[i].rnti);
        log(" - dl[%d]: %d\n", i, data->additional_data.ues_thp[i].dl);
        log(" - ul[%d]: %d\n", i, data->additional_data.ues_thp[i].ul);
        log(" - unres_dl[%d]: %d\n", i, data->additional_data.ues_thp_unres[i].dl);
        log(" - unres_ul[%d]: %d\n", i, data->additional_data.ues_thp_unres[i].ul);
    }
    log("ADDITIONAL.packetDropRateDl: %d\n", data->additional_data.packetDropRateDl);

    log("\n");
}


void oai_data_free(oai_data_t *data) {
    free(data->nrcelldu.mcc);
    data->nrcelldu.mcc = 0;
    free(data->nrcelldu.mnc);
    data->nrcelldu.mnc = 0;

    free(data->device_data.gnbName);
    data->device_data.gnbName = 0;
    free(data->device_data.vendor);
    data->device_data.vendor = 0;


    free(data->additional_data.frameType);
    data->additional_data.frameType = 0;

    free(data->additional_data.ues);
    data->additional_data.ues = 0;

    free(data->additional_data.ues_thp);
    data->additional_data.ues_thp = 0;

    free(data->additional_data.ues_thp_unres);
    data->additional_data.ues_thp_unres = 0;

    for (int i = 0; i < data->num_nrcellcu; ++i) {
      free(data->nrcellcu[i].mcc);
      data->nrcellcu[i].mcc = 0;
      free(data->nrcellcu[i].mnc);
      data->nrcellcu[i].mnc = 0;
    }
    free(data->nrcellcu);
    data->nrcellcu = 0;

    free(data);
}
