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


#ifndef NODE_TYPE__H_
#define NODE_TYPE__H_

typedef enum {
  NODE_TYPE_CUCP,
  NODE_TYPE_CUUP,
  NODE_TYPE_DU,
  NODE_TYPE_FLEXRIC,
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
    case NODE_TYPE_FLEXRIC:
        return "FLEXRIC";
    default:
        return NULL;
    }
}

#define NODE_HAS_DU(NT) ((NT) == NODE_TYPE_DU || (NT) == NODE_TYPE_gNB)
#define NODE_HAS_CUCP(NT) ((NT) == NODE_TYPE_CUCP || (NT) == NODE_TYPE_gNB)
#define NODE_HAS_CUUP(NT) ((NT) == NODE_TYPE_CUUP || (NT) == NODE_TYPE_gNB)
#define NODE_HAS_FLEXRIC(NT) ((NT) == NODE_TYPE_FLEXRIC)

#endif /* NODE_TYPE__H_ */
