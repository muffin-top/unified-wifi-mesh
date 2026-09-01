/**
 * Copyright 2023 Comcast Cable Communications Management, LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef DM_NEIGHBOR_H
#define DM_NEIGHBOR_H

#include "em_base.h"

class dm_neighbor_t {
public:
    em_long_string_t    m_key;
    em_neighbor_t    m_neighbor_info;

public:
    int init() { memset(&m_neighbor_info, 0, sizeof(em_neighbor_t)); return 0; }
    em_neighbor_t *get_neighbor_info() { return &m_neighbor_info; }
    int decode(const cJSON *obj, void *parent_id);
    void encode(cJSON *obj, bool summary = false);
    static int parse_neighbor_from_key(const char *key, em_neighbor_t *id);
    void operator = (const dm_neighbor_t& obj);
 
    dm_neighbor_t(em_neighbor_t *neighbor);
    dm_neighbor_t(const dm_neighbor_t& neighbor);
    dm_neighbor_t();
    ~dm_neighbor_t() { }
};

#endif
