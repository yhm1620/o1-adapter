/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#include <stdint.h>
#include "common/config.h"
#include "oai/oai_data.h"
#include "alarms/alarms.h"

int netconf_data_init(const config_t *config);
int netconf_data_alarms_init(const alarm_t **alarms);
int netconf_data_free();

int netconf_data_update_full(const oai_data_t *oai, node_type_t nt);
int netconf_data_update_bwp_dl(const oai_data_t *oai);
int netconf_data_update_bwp_ul(const oai_data_t *oai);
int netconf_data_update_nrcelldu(const oai_data_t *oai);
int netconf_data_update_alarm(const alarm_t *alarm, int notification_id);
