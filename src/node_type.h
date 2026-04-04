/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 * Copyright: Fraunhofer Heinrich Hertz Institute
 */


#ifndef NODE_TYPE__H_
#define NODE_TYPE__H_

typedef enum {
  NODE_TYPE_CUCP,
  NODE_TYPE_CUUP,
  NODE_TYPE_DU,
  NODE_TYPE_gNB
} node_type_t;

#include <stdlib.h>
static inline const char *get_node_type_str(node_type_t nt) {
    switch (nt) {
    case NODE_TYPE_gNB:
        return "gNB";
    case NODE_TYPE_CUCP:
        return "CU-CP";
    case NODE_TYPE_CUUP:
        return "CU-UP";
    case NODE_TYPE_DU:
        return "DU";
    default:
        return NULL;
    }
}

#define NODE_HAS_DU(NT) ((NT) == NODE_TYPE_DU || (NT) == NODE_TYPE_gNB)
#define NODE_HAS_CUCP(NT) ((NT) == NODE_TYPE_CUCP || (NT) == NODE_TYPE_gNB)
#define NODE_HAS_CUUP(NT) ((NT) == NODE_TYPE_CUUP || (NT) == NODE_TYPE_gNB)

#endif /* NODE_TYPE__H_ */
