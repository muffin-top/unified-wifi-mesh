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
#include "dm_neighbor.h"
#include "dm_easy_mesh.h"
#include "dm_easy_mesh_ctrl.h"

void dm_neighbor_t::encode(cJSON *obj, bool summary)
{
    char mac_str[32];

    cJSON_AddStringToObject(obj, "NetID", m_neighbor_info.net_id);

    dm_easy_mesh_t::macbytes_to_string(m_neighbor_info.discoverer_mac, mac_str);
    cJSON_AddStringToObject(obj, "DiscovererMAC", mac_str);

    dm_easy_mesh_t::macbytes_to_string(m_neighbor_info.discoveree_mac, mac_str);
    cJSON_AddStringToObject(obj, "DiscovereeMAC", mac_str);

    cJSON_AddNumberToObject(obj, "Media", m_neighbor_info.media);

    if (summary == true) {
        return;
    }

    dm_easy_mesh_t::macbytes_to_string(m_neighbor_info.bssid, mac_str);
    cJSON_AddStringToObject(obj, "BSSID", mac_str);

    cJSON_AddStringToObject(obj, "SSID", reinterpret_cast<char *>(m_neighbor_info.ssid));

    cJSON_AddNumberToObject(obj, "SignalStrength", m_neighbor_info.signal_strength);
    cJSON_AddNumberToObject(obj, "Bandwidth", m_neighbor_info.bandwidth);
    cJSON_AddNumberToObject(obj, "BssColor", m_neighbor_info.bss_color);
    cJSON_AddNumberToObject(obj, "ChannelUtilization", m_neighbor_info.channel_util);
    cJSON_AddNumberToObject(obj, "StaCount", m_neighbor_info.sta_count);
    cJSON_AddNumberToObject(obj, "BssLoadElementPresent", m_neighbor_info.bss_load_element_present);
}

int dm_neighbor_t::decode(const cJSON *obj, void *parent_id)
{
    cJSON *tmp;

    (void)parent_id;

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "NetID")) != NULL) {
        strncpy(m_neighbor_info.net_id, tmp->valuestring, sizeof(m_neighbor_info.net_id));
        m_neighbor_info.net_id[sizeof(m_neighbor_info.net_id) - 1] = '\0';
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "DiscovererMAC")) != NULL) {
        dm_easy_mesh_t::string_to_macbytes(tmp->valuestring, m_neighbor_info.discoverer_mac);
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "DiscovereeMAC")) != NULL) {
        dm_easy_mesh_t::string_to_macbytes(tmp->valuestring, m_neighbor_info.discoveree_mac);
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "Media")) != NULL) {
        m_neighbor_info.media = static_cast<em_media_type_t>(tmp->valueint);
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "BSSID")) != NULL) {
        dm_easy_mesh_t::string_to_macbytes(tmp->valuestring, m_neighbor_info.bssid);
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "SSID")) != NULL) {
        strncpy((char *)m_neighbor_info.ssid, tmp->valuestring, sizeof(m_neighbor_info.ssid));
        ((char *)m_neighbor_info.ssid)[sizeof(m_neighbor_info.ssid) - 1] = '\0';
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "SignalStrength")) != NULL) {
        m_neighbor_info.signal_strength = (signed char)tmp->valueint;
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "Bandwidth")) != NULL) {
        m_neighbor_info.bandwidth = (wifi_channelBandwidth_t)tmp->valueint;
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "BssColor")) != NULL) {
        m_neighbor_info.bss_color = (unsigned char)tmp->valueint;
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "ChannelUtilization")) != NULL) {
        m_neighbor_info.channel_util = (unsigned char)tmp->valueint;
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "StaCount")) != NULL) {
        m_neighbor_info.sta_count = (unsigned short)tmp->valueint;
    }

    if ((tmp = cJSON_GetObjectItem((cJSON *)obj, "BssLoadElementPresent")) != NULL) {
        m_neighbor_info.bss_load_element_present = (unsigned char)tmp->valueint;
    }

    return 0;
}


void dm_neighbor_t::operator=(const dm_neighbor_t& obj)
{
    if (this == &obj) {
        return;
    }
    memcpy(m_key, obj.m_key, sizeof(m_key));
    memcpy(&m_neighbor_info, &obj.m_neighbor_info, sizeof(em_neighbor_t));
}

int dm_neighbor_t::parse_neighbor_from_key(const char *key, em_neighbor_t *id)
{
    em_long_string_t str;
    char *tmp, *remain;
    unsigned int i = 0;

    memset(id, 0, sizeof(em_neighbor_t));

    strncpy(str, key, sizeof(str));
    str[sizeof(str) - 1] = '\0';

    remain = str;

    while ((tmp = strchr(remain, '@')) != NULL) {

        *tmp = '\0';

        if (i == 0) {
            strncpy(id->net_id, remain, sizeof(id->net_id));
            id->net_id[sizeof(id->net_id) - 1] = '\0';
        } else if (i == 1) {
            dm_easy_mesh_t::string_to_macbytes(remain, id->discoverer_mac);
        }

        remain = tmp + 1;
        i++;
    }

    if (i == 2) {
        dm_easy_mesh_t::string_to_macbytes(remain, id->discoveree_mac);
    }

    return 0;
}

dm_neighbor_t::dm_neighbor_t(const dm_neighbor_t& neighbor)
{
    memcpy(m_key, neighbor.m_key, sizeof(m_key));
    memcpy(&m_neighbor_info, &neighbor.m_neighbor_info, sizeof(em_neighbor_t));
}

dm_neighbor_t::dm_neighbor_t(em_neighbor_t *neighbor)
{
    init();
    if (neighbor != NULL) {
        memcpy(&m_neighbor_info, neighbor, sizeof(em_neighbor_t));
    }
}

dm_neighbor_t::dm_neighbor_t()
{
    init();
}

