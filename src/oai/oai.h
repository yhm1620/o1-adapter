/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */

#pragma once

#include "oai_data.h"
#include "node_type.h"

int oai_init();
int oai_free();

int oai_data_feed(const oai_data_t *data, node_type_t nt);
