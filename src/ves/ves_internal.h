/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#pragma once

#include "common/config.h"
#include "ves.h"

typedef struct ves_common_header {
    ves_info_t info;
    int seq_id;
} ves_common_header_t;

extern const config_t *ves_config;
extern ves_common_header_t ves_common_header;

int ves_execute(const char* content, const char *domain, const char *event_type, const char *priority);
int ves_vsftp_daemon_init(void);
int ves_vsftp_daemon_deinit(void);
int ves_sftp_daemon_init(void);
int ves_sftp_daemon_deinit(void);
