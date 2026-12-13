/*
 * Copyright (C) 2026 The Black Boxx Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * The nl80211 vendor interface of the MediaTek gen4m WLAN driver built for
 * this device. Values are the driver's own (os/linux/include/gl_vendor.h);
 * every command below is registered with GOOGLE_OUI in mtk_wlan_vendor_ops
 * (os/linux/gl_init.c). See README.md for line references.
 */

#ifndef __WIFI_HAL_MTK_VENDOR_H__
#define __WIFI_HAL_MTK_VENDOR_H__

/* Sub-commands (gl_vendor.h enum WIFI_SUB_COMMAND, DEBUG_SUB_COMMAND,
 * WIFI_OFFLOAD_SUB_COMMAND). */
enum {
    WIFI_SUBCMD_GET_CHANNEL_LIST = 0x0001,
    WIFI_SUBCMD_GET_FEATURE_SET = 0x0002,
    WIFI_SUBCMD_SET_PNO_RANDOM_MAC_OUI = 0x0004,
    WIFI_SUBCMD_SET_COUNTRY_CODE = 0x0006,
    WIFI_SUBCMD_SET_RSSI_MONITOR = 0x0007,
    WIFI_SUBCMD_GET_ROAMING_CAPABILITIES = 0x0008,
    WIFI_SUBCMD_CONFIG_ROAMING = 0x000a,
    WIFI_SUBCMD_ENABLE_ROAMING = 0x000b,
    WIFI_SUBCMD_SELECT_TX_POWER_SCENARIO = 0x000c,
    LOGGER_GET_VER = 0x1401,
    WIFI_OFFLOAD_START_MKEEP_ALIVE = 0x1600,
    WIFI_OFFLOAD_STOP_MKEEP_ALIVE = 0x1601,
};

/* Vendor events (gl_vendor.h enum WIFI_VENDOR_EVENT). */
enum {
    WIFI_EVENT_RSSI_MONITOR = 7,
};

/* Attributes (gl_vendor.h enum WIFI_ATTRIBUTE). */
enum {
    WIFI_ATTRIBUTE_BAND = 1,
    WIFI_ATTRIBUTE_NUM_CHANNELS = 2,
    WIFI_ATTRIBUTE_CHANNEL_LIST = 3,
    WIFI_ATTRIBUTE_PNO_RANDOM_MAC_OUI = 6,
    WIFI_ATTRIBUTE_COUNTRY_CODE = 8,
    WIFI_ATTRIBUTE_MAX_RSSI = 9,
    WIFI_ATTRIBUTE_MIN_RSSI = 10,
    WIFI_ATTRIBUTE_RSSI_MONITOR_START = 11,
    WIFI_ATTRIBUTE_ROAMING_CAPABILITIES = 12,
    WIFI_ATTRIBUTE_ROAMING_BLACKLIST_NUM = 13,
    WIFI_ATTRIBUTE_ROAMING_BLACKLIST_BSSID = 14,
    WIFI_ATTRIBUTE_ROAMING_WHITELIST_NUM = 15,
    WIFI_ATTRIBUTE_ROAMING_WHITELIST_SSID = 16,
    WIFI_ATTRIBUTE_ROAMING_STATE = 17,
    WIFI_ATTRIBUTE_TX_POWER_SCENARIO = 18,
};

/* gl_vendor.h enum LOGGER_ATTRIBUTE. */
enum {
    LOGGER_ATTRIBUTE_DRIVER_VER = 0,
    LOGGER_ATTRIBUTE_FW_VER = 1,
};

/* gl_vendor.h enum WIFI_MKEEP_ALIVE_ATTRIBUTE. */
enum {
    MKEEP_ALIVE_ATTRIBUTE_ID = 1,
    MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN = 2,
    MKEEP_ALIVE_ATTRIBUTE_IP_PKT = 3,
    MKEEP_ALIVE_ATTRIBUTE_SRC_MAC_ADDR = 4,
    MKEEP_ALIVE_ATTRIBUTE_DST_MAC_ADDR = 5,
    MKEEP_ALIVE_ATTRIBUTE_PERIOD_MSEC = 6,
};

/* gl_vendor.h struct PARAM_RSSI_MONITOR_EVENT; version 1 is what the driver
 * sends (gl_vendor.c, mtk_cfg80211_vendor_event_rssi_beyond_range). */
#define MTK_RSSI_MONITOR_EVT_VERSION 1
struct mtk_rssi_monitor_event {
    uint8_t version;
    int8_t rssi;
    uint8_t bssid[6];
} __attribute__((packed));

/* The driver reads at most this many IP packet bytes for keep-alive
 * (gl_vendor.c, mtk_cfg80211_vendor_packet_keep_alive_start). */
#define MTK_MKEEP_ALIVE_IP_PKT_MAX 256

#endif
