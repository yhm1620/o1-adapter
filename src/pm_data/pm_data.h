/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#pragma once

#include "common/config.h"

typedef struct pm_data {
    int numUes;
    int load;
    long int ue_thp_dl_sum;
    long int ue_thp_ul_sum;
} pm_data_t;

typedef struct pm_data_info {
    char *vendor;
} pm_data_info_t;

int pm_data_init(const config_t *config);
int pm_data_set_info(const pm_data_info_t *info);
int pm_data_free();
void pm_data_loop();

int pm_data_feed(const pm_data_t *pm_data);

