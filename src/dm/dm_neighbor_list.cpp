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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <assert.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <linux/filter.h>
#include <netinet/ether.h>
#include <netpacket/packet.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/time.h>
#include <unistd.h>
#include "em_cmd.h"
#include "dm_neighbor_list.h"
#include "dm_easy_mesh.h"
#include "dm_easy_mesh_ctrl.h"

int dm_neighbor_list_t::get_config(cJSON *obj_arr, void *parent, bool summary)
{
    return 0;
}



int dm_neighbor_list_t::set_config(db_client_t& db_client, const cJSON *obj, void *parent_id)
{
    dm_neighbor_t neighbor;
    neighbor.decode(obj, parent_id);
    return set_config(db_client, neighbor, parent_id);
}

int dm_neighbor_list_t::set_config(db_client_t& db_client, dm_neighbor_t& neighbor, void *parent_id)
{
    dm_orch_type_t op;
    (void)parent_id;
    op = get_dm_orch_type(db_client, neighbor);

    update_db(db_client, op, neighbor.get_neighbor_info());

    update_list(neighbor, op);

    return 0;
}

dm_orch_type_t dm_neighbor_list_t::get_dm_orch_type(db_client_t& db_client,
                                                    const dm_neighbor_t &nbr)
{
    dm_neighbor_t *pnbr;
    mac_addr_str_t discoverer_mac_str;
    mac_addr_str_t discoveree_mac_str;
    em_long_string_t key;

    dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (nbr.m_neighbor_info.discoverer_mac), discoverer_mac_str);
    dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (nbr.m_neighbor_info.discoveree_mac), discoveree_mac_str);

    snprintf(key, sizeof(key), "%s@%s",
             discoverer_mac_str,
             discoveree_mac_str);

    pnbr = get_neighbor(key);

    if (pnbr != NULL) {

        if (entry_exists_in_table(db_client, key) == false) {
            return dm_orch_type_db_insert;
        }

     // pherur implement == operator on the dm_neighbor_t objects
     //   if (*pnbr == nbr) {
     //       return dm_orch_type_none;
     //   }

        return dm_orch_type_db_update;
    }

    return dm_orch_type_db_insert;
}

void dm_neighbor_list_t::update_list(const dm_neighbor_t &nbr, dm_orch_type_t op)
{
    mac_addr_str_t discoverer_mac_str;
    mac_addr_str_t discoveree_mac_str;
    em_long_string_t key;

    dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (nbr.m_neighbor_info.discoverer_mac), discoverer_mac_str);
    dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (nbr.m_neighbor_info.discoveree_mac), discoveree_mac_str);

    snprintf(key, sizeof(key), "%s@%s",
             discoverer_mac_str,
             discoveree_mac_str);

    switch (op) {
        case dm_orch_type_db_insert:
        case dm_orch_type_db_update:
            put_neighbor(key, &nbr);
            break;

        case dm_orch_type_db_delete:
            remove_neighbor(key);
            break;

        case dm_orch_type_none:
        default:
            break;
    }
}

void dm_neighbor_list_t::delete_list()
{
    dm_neighbor_t *pnbr, *tmp;
    mac_addr_str_t discoverer_mac_str;
    mac_addr_str_t discoveree_mac_str;
    em_long_string_t key;

    pnbr = get_first_neighbor();

    while (pnbr != NULL) {

        tmp = pnbr;
        pnbr = get_next_neighbor(pnbr);

        dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (tmp->m_neighbor_info.discoverer_mac),
                                           discoverer_mac_str);

        dm_easy_mesh_t::macbytes_to_string(const_cast<unsigned char *> (tmp->m_neighbor_info.discoveree_mac),
                                           discoveree_mac_str);

        snprintf(key, sizeof(key), "%s@%s",
                 discoverer_mac_str,
                 discoveree_mac_str);

        remove_neighbor(key);
    }
}

bool dm_neighbor_list_t::operator == (const db_easy_mesh_t& obj)
{
    return true;
}

int dm_neighbor_list_t::update_db(db_client_t& db_client, dm_orch_type_t op, void *data)
{
    int ret = 0;
    // pherur TBI
    return ret;
}

bool dm_neighbor_list_t::search_db(db_client_t& db_client, void *ctx, void *key)
{
    em_long_string_t    str;

    while (db_client.next_result(ctx)) {
        db_client.get_string(ctx, str, 1);

        if (strncmp(str, static_cast<char *> (key), strlen(static_cast<char *> (key))) == 0) {
            return true;
        }
    }

    return false;
}

int dm_neighbor_list_t::sync_db(db_client_t& db_client, void *ctx)
{
    int rc = 0;

    // pherur TBI

    return rc;

}

void dm_neighbor_list_t::init_table()
{
    snprintf(m_table_name, sizeof(m_table_name), "%s", "NeighborList");
}


void dm_neighbor_list_t::init_columns()
{
    m_num_cols = 0;

    m_columns[m_num_cols++] = db_column_t("DiscovererMAC", db_data_type_char, 17);
    m_columns[m_num_cols++] = db_column_t("DiscovereeMAC", db_data_type_char, 17);
    m_columns[m_num_cols++] = db_column_t("Media", db_data_type_int, 0);

    m_columns[m_num_cols++] = db_column_t("BSSID", db_data_type_char, 17);
    m_columns[m_num_cols++] = db_column_t("SSID", db_data_type_char, 32);

    m_columns[m_num_cols++] = db_column_t("SignalStrength", db_data_type_int, 0);
    m_columns[m_num_cols++] = db_column_t("Bandwidth", db_data_type_int, 0);
    m_columns[m_num_cols++] = db_column_t("BssColor", db_data_type_int, 0);
    m_columns[m_num_cols++] = db_column_t("ChannelUtilization", db_data_type_int, 0);
    m_columns[m_num_cols++] = db_column_t("StaCount", db_data_type_int, 0);
    m_columns[m_num_cols++] = db_column_t("BssLoadElementPresent", db_data_type_int, 0);
}

int dm_neighbor_list_t::init()
{
    init_table();
    init_columns();
    return 0;
}

/*
virtual dm_neighbor_t* get_first_neighbor() = 0;
virtual dm_neighbor_t* get_next_neighbor(dm_neighbor_t*) = 0;
virtual dm_neighbor_t* get_neighbor(const char*) = 0;
virtual void remove_neighbor(const char*) = 0;
virtual void put_neighbor(const char*, const dm_neighbor_t*) = 0;
*/