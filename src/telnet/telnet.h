/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#pragma once

typedef enum {
    TELNET_ON_CONNECTED,        // gracefully started
    TELNET_ON_DISCONNECTED,     // gracefully disconneted
    TELNET_ON_CLOSED,           // ungracefully disconnected
    TELNET_ON_DATA,             // unrequested data received
} telnet_on_event_type_t;

typedef void(*telnet_on_event_t)(void);
typedef void(*telnet_on_data_t)(const char *data);

int telnet_local_init();
int telnet_local_free();

int telnet_local_connect(const char *hostname, int port);
int telnet_local_disconnect();
int telnet_local_is_connected();

int telnet_local_register_callback(telnet_on_event_type_t event, telnet_on_event_t callback);

int telnet_local_wait_for_prompt();

char *telnet_get_o1_stats();
int telnet_change_bandwidth(int new_bandwidth);



int telnet_test_ls();
