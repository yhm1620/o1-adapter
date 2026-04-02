/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#pragma once

#include <stdbool.h>
#include "common/config.h"

typedef struct ves_info {
    char *vendor;
    char *managed_element_id;   // string containing a number
} ves_info_t;

typedef struct ves_pnf_registration_data {
    char *mac_address;
    char *ip_v6_address;        // can be null or empty
} ves_pnf_registration_data_t;

typedef struct ves_file_ready {
    char *file_location;
    int file_size;
    int notification_id;
} ves_file_ready_t;

typedef struct ves_alarm {
    char *alarm;    //@alarm@ number-of-ue-exceeded
    char *severity; //@severity@ MINOR
    char *type;     //@alarm-type@ COMMUNICATION_ALARM
    char *object_instance;
    int notification_id;
} ves_alarm_t;

int ves_init(const config_t *config);
int ves_set_info(const ves_info_t *info);
void ves_free();
void ves_loop();

int ves_pnf_registration_execute(const ves_pnf_registration_data_t *data);
int ves_fileready_execute(const ves_file_ready_t *data);
int ves_alarm_new_execute(const ves_alarm_t *data);
int ves_alarm_clear_execute(const ves_alarm_t *data);
int ves_heartbeat_execute();
