/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Portions copyright (C) 2017 Broadcom Limited
 * Portions copyright (C) 2026 The Black Boxx Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Vendor part of the Wi-Fi legacy HAL (libwifi-hal-mt66xx) for the MediaTek
 * gen4m driver of the C17S. Socket setup, the event loop and cleanup follow
 * AOSP hardware/broadcom/wlan/bcmdhd/wifi_hal/wifi_hal.cpp; the commands
 * speak the gen4m vendor interface (mtk_vendor.h). The set of functions
 * offered, and what each returns, is the factory library's; see README.md.
 */

#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <dirent.h>
#include <net/if.h>

#include <linux/rtnetlink.h>
#include <netlink/attr.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/family.h>
#include <netlink/genl/genl.h>
#include <netlink/handlers.h>
#include <netlink/msg.h>
#include <netlink/netlink.h>
#include <netlink/socket.h>

#include "wifi_hal.h"
#include "common.h"
#include "cpp_bindings.h"

/*
 * libnl is linked statically, so it cannot share port numbers across the
 * process; fixed ports per socket as in the AOSP Broadcom HAL.
 */
#define WIFI_HAL_CMD_SOCK_PORT       644
#define WIFI_HAL_EVENT_SOCK_PORT     645

/* Keep-alive slots and packet size accepted (factory library; the driver
 * reads at most MTK_MKEEP_ALIVE_IP_PKT_MAX bytes). */
#define N_AVAIL_ID 3

static void internal_event_handler(wifi_handle handle, int events);
static int internal_no_seq_check(nl_msg *msg, void *arg);
static int internal_valid_message_handler(nl_msg *msg, void *arg);
static int wifi_get_multicast_id(wifi_handle handle, const char *name, const char *group);
static int wifi_add_membership(wifi_handle handle, const char *group);
static wifi_error wifi_init_interfaces(wifi_handle handle);
static wifi_error wifi_start_rssi_monitoring(wifi_request_id id, wifi_interface_handle iface,
        s8 max_rssi, s8 min_rssi, wifi_rssi_event_handler eh);
static wifi_error wifi_stop_rssi_monitoring(wifi_request_id id, wifi_interface_handle iface);

/* Functions the factory library offered without a driver command. */
static wifi_error wifi_wait_for_driver_ready_c17s(void) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_gscan_capabilities_c17s(wifi_interface_handle,
        wifi_gscan_capabilities *) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_set_nodfs_flag_c17s(wifi_interface_handle, u32) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_start_logging_c17s(wifi_interface_handle, u32, u32, u32, u32, char *) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_set_log_handler_c17s(wifi_request_id, wifi_interface_handle,
        wifi_ring_buffer_data_handler) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_reset_log_handler_c17s(wifi_request_id, wifi_interface_handle) {
    return WIFI_SUCCESS;
}

/* Sizes the factory (arm64) library cleared. */
#ifdef __LP64__
static_assert(sizeof(wifi_ring_buffer_status) == 60, "ring status layout");
#endif

static wifi_error wifi_get_ring_buffers_status_c17s(wifi_interface_handle, u32 *num_rings,
        wifi_ring_buffer_status *status) {
    if (num_rings == NULL || status == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *num_rings = 1;
    memset(status, 0, sizeof(*status));
    strncpy((char *)status->name, "dummy", sizeof(status->name));
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_logger_supported_feature_set_c17s(wifi_interface_handle,
        unsigned int *support) {
    if (support == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *support = 0;
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_ring_data_c17s(wifi_interface_handle, char *) {
    return WIFI_SUCCESS;
}

#ifdef __LP64__
static_assert(sizeof(WLAN_DRIVER_WAKE_REASON_CNT) == 96, "wake reason layout");
#endif

static wifi_error wifi_get_wake_reason_stats_c17s(wifi_interface_handle,
        WLAN_DRIVER_WAKE_REASON_CNT *cnt) {
    if (cnt == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    memset(cnt, 0, sizeof(*cnt));
    return WIFI_SUCCESS;
}

static wifi_error wifi_configure_nd_offload_c17s(wifi_interface_handle, u8) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_driver_memory_dump_c17s(wifi_interface_handle,
        wifi_driver_memory_dump_callbacks) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_start_pkt_fate_monitoring_c17s(wifi_interface_handle) {
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_tx_pkt_fates_c17s(wifi_interface_handle, wifi_tx_report *, size_t,
        size_t *n_provided_fates) {
    if (n_provided_fates == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *n_provided_fates = 0;
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_rx_pkt_fates_c17s(wifi_interface_handle, wifi_rx_report *, size_t,
        size_t *n_provided_fates) {
    if (n_provided_fates == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *n_provided_fates = 0;
    return WIFI_SUCCESS;
}

static wifi_error wifi_get_packet_filter_capabilities_c17s(wifi_interface_handle,
        u32 *version, u32 *max_len) {
    if (version == NULL || max_len == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *version = 0;
    *max_len = 0;
    return WIFI_SUCCESS;
}

wifi_error init_wifi_vendor_hal_func_table(wifi_hal_fn *fn)
{
    if (fn == NULL) {
        return WIFI_ERROR_UNKNOWN;
    }
    fn->wifi_initialize = wifi_initialize;
    fn->wifi_wait_for_driver_ready = wifi_wait_for_driver_ready_c17s;
    fn->wifi_cleanup = wifi_cleanup;
    fn->wifi_event_loop = wifi_event_loop;
    fn->wifi_get_supported_feature_set = wifi_get_supported_feature_set;
    fn->wifi_set_scanning_mac_oui = wifi_set_scanning_mac_oui;
    fn->wifi_get_ifaces = wifi_get_ifaces;
    fn->wifi_get_iface_name = wifi_get_iface_name;
    fn->wifi_get_gscan_capabilities = wifi_get_gscan_capabilities_c17s;
    fn->wifi_get_valid_channels = wifi_get_valid_channels;
    fn->wifi_set_nodfs_flag = wifi_set_nodfs_flag_c17s;
    fn->wifi_start_logging = wifi_start_logging_c17s;
    fn->wifi_set_country_code = wifi_set_country_code;
    fn->wifi_set_log_handler = wifi_set_log_handler_c17s;
    fn->wifi_reset_log_handler = wifi_reset_log_handler_c17s;
    fn->wifi_get_firmware_version = wifi_get_firmware_version;
    fn->wifi_get_ring_buffers_status = wifi_get_ring_buffers_status_c17s;
    fn->wifi_get_logger_supported_feature_set = wifi_get_logger_supported_feature_set_c17s;
    fn->wifi_get_ring_data = wifi_get_ring_data_c17s;
    fn->wifi_get_driver_version = wifi_get_driver_version;
    fn->wifi_start_sending_offloaded_packet = wifi_start_sending_offloaded_packet;
    fn->wifi_stop_sending_offloaded_packet = wifi_stop_sending_offloaded_packet;
    fn->wifi_start_rssi_monitoring = wifi_start_rssi_monitoring;
    fn->wifi_stop_rssi_monitoring = wifi_stop_rssi_monitoring;
    fn->wifi_get_wake_reason_stats = wifi_get_wake_reason_stats_c17s;
    fn->wifi_configure_nd_offload = wifi_configure_nd_offload_c17s;
    fn->wifi_get_driver_memory_dump = wifi_get_driver_memory_dump_c17s;
    fn->wifi_start_pkt_fate_monitoring = wifi_start_pkt_fate_monitoring_c17s;
    fn->wifi_get_tx_pkt_fates = wifi_get_tx_pkt_fates_c17s;
    fn->wifi_get_rx_pkt_fates = wifi_get_rx_pkt_fates_c17s;
    fn->wifi_select_tx_power_scenario = wifi_select_tx_power_scenario;
    fn->wifi_reset_tx_power_scenario = wifi_reset_tx_power_scenario;
    fn->wifi_get_packet_filter_capabilities = wifi_get_packet_filter_capabilities_c17s;
    fn->wifi_get_roaming_capabilities = wifi_get_roaming_capabilities;
    fn->wifi_enable_firmware_roaming = wifi_enable_firmware_roaming;
    fn->wifi_configure_roaming = wifi_configure_roaming;
    return WIFI_SUCCESS;
}

/* Initialize/Cleanup */

void wifi_socket_set_local_port(struct nl_sock *sock, uint32_t port)
{
    uint32_t pid = getpid() & 0x3FFFFF;
    nl_socket_set_local_port(sock, pid + (port << 22));
}

static nl_sock *wifi_create_nl_socket(int port)
{
    struct nl_sock *sock = nl_socket_alloc();
    if (sock == NULL) {
        ALOGE("Could not create handle");
        return NULL;
    }

    wifi_socket_set_local_port(sock, port);

    if (nl_connect(sock, NETLINK_GENERIC)) {
        ALOGE("Could not connect handle");
        nl_socket_free(sock);
        return NULL;
    }

    return sock;
}

wifi_error wifi_initialize(wifi_handle *handle)
{
    ALOGI("Wifi HAL initializing");
    hal_info *info = (hal_info *)malloc(sizeof(hal_info));
    if (info == NULL) {
        ALOGE("Could not allocate hal_info");
        return WIFI_ERROR_UNKNOWN;
    }

    memset(info, 0, sizeof(*info));

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, info->cleanup_socks) == -1) {
        ALOGE("Could not create cleanup sockets");
        free(info);
        return WIFI_ERROR_UNKNOWN;
    }

    struct nl_sock *cmd_sock = wifi_create_nl_socket(WIFI_HAL_CMD_SOCK_PORT);
    if (cmd_sock == NULL) {
        ALOGE("Could not create handle");
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_UNKNOWN;
    }

    struct nl_sock *event_sock = wifi_create_nl_socket(WIFI_HAL_EVENT_SOCK_PORT);
    if (event_sock == NULL) {
        ALOGE("Could not create handle");
        nl_socket_free(cmd_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_UNKNOWN;
    }

    struct nl_cb *cb = nl_socket_get_cb(event_sock);
    if (cb == NULL) {
        ALOGE("Could not create handle");
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_UNKNOWN;
    }

    nl_cb_set(cb, NL_CB_SEQ_CHECK, NL_CB_CUSTOM, internal_no_seq_check, info);
    nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, internal_valid_message_handler, info);
    nl_cb_put(cb);

    info->cmd_sock = cmd_sock;
    info->event_sock = event_sock;
    info->clean_up = false;
    info->in_event_loop = false;

    info->event_cb = (cb_info *)malloc(sizeof(cb_info) * DEFAULT_EVENT_CB_SIZE);
    if (info->event_cb == NULL) {
        ALOGE("Could not allocate cb_info array");
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    info->alloc_event_cb = DEFAULT_EVENT_CB_SIZE;
    info->num_event_cb = 0;

    info->cmd = (cmd_info *)malloc(sizeof(cmd_info) * DEFAULT_CMD_SIZE);
    if (info->cmd == NULL) {
        ALOGE("Could not allocate cmd_info array");
        free(info->event_cb);
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    info->alloc_cmd = DEFAULT_CMD_SIZE;
    info->num_cmd = 0;

    info->nl80211_family_id = genl_ctrl_resolve(cmd_sock, "nl80211");
    if (info->nl80211_family_id < 0) {
        ALOGE("Could not resolve nl80211 familty id");
        free(info->cmd);
        free(info->event_cb);
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_UNKNOWN;
    }

    pthread_mutex_init(&info->cb_lock, NULL);

    *handle = (wifi_handle) info;

    if (wifi_init_interfaces(*handle) != WIFI_SUCCESS) {
        ALOGE("No wifi interface found");
        pthread_mutex_destroy(&info->cb_lock);
        free(info->cmd);
        free(info->event_cb);
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_NOT_AVAILABLE;
    }

    if ((wifi_add_membership(*handle, "scan") < 0) ||
        (wifi_add_membership(*handle, "mlme")  < 0) ||
        (wifi_add_membership(*handle, "regulatory") < 0) ||
        (wifi_add_membership(*handle, "vendor") < 0)) {
        ALOGE("Add membership failed");
        for (int i = 0; i < info->num_interfaces; i++) {
            free(info->interfaces[i]);
        }
        free(info->interfaces);
        pthread_mutex_destroy(&info->cb_lock);
        free(info->cmd);
        free(info->event_cb);
        nl_socket_free(cmd_sock);
        nl_socket_free(event_sock);
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        free(info);
        return WIFI_ERROR_NOT_AVAILABLE;
    }

    ALOGI("Wifi HAL initialized successfully: nl80211_family_id=%d, found %d interfaces",
            info->nl80211_family_id, info->num_interfaces);
    return WIFI_SUCCESS;
}

static int wifi_add_membership(wifi_handle handle, const char *group)
{
    hal_info *info = getHalInfo(handle);

    int id = wifi_get_multicast_id(handle, "nl80211", group);
    if (id < 0) {
        ALOGE("Could not find group %s", group);
        return id;
    }

    int ret = nl_socket_add_membership(info->event_sock, id);
    if (ret < 0) {
        ALOGE("Could not add membership to group %s", group);
    }

    return ret;
}

static void internal_cleaned_up_handler(wifi_handle handle)
{
    hal_info *info = getHalInfo(handle);
    wifi_cleaned_up_handler cleaned_up_handler = info->cleaned_up_handler;

    if (info->cmd_sock != 0) {
        close(info->cleanup_socks[0]);
        close(info->cleanup_socks[1]);
        nl_socket_free(info->cmd_sock);
        nl_socket_free(info->event_sock);
        info->cmd_sock = NULL;
        info->event_sock = NULL;
    }

    for (int i = 0; i < info->num_interfaces; i++) {
        free(info->interfaces[i]);
    }
    free(info->interfaces);
    free(info->cmd);
    free(info->event_cb);

    (*cleaned_up_handler)(handle);
    pthread_mutex_destroy(&info->cb_lock);
    free(info);

    ALOGI("Internal cleanup completed");
}

void wifi_cleanup(wifi_handle handle, wifi_cleaned_up_handler handler)
{
    hal_info *info = getHalInfo(handle);
    char buf[64];

    info->cleaned_up_handler = handler;
    if (TEMP_FAILURE_RETRY(write(info->cleanup_socks[0], "Exit", 4)) < 1) {
        ALOGE("could not write to the cleanup socket");
    } else {
        memset(buf, 0, sizeof(buf));
        ssize_t result = TEMP_FAILURE_RETRY(read(info->cleanup_socks[0], buf, sizeof(buf)));
        ALOGE("%s: Read after POLL returned %zd, error no = %d (%s)", __FUNCTION__,
               result, errno, strerror(errno));
        if (strncmp(buf, "Done", 4) == 0) {
            ALOGE("Event processing terminated");
        } else {
            ALOGD("Rx'ed %s", buf);
        }
    }
    info->clean_up = true;
    pthread_mutex_lock(&info->cb_lock);

    int bad_commands = 0;

    for (int i = 0; i < info->num_event_cb; i++) {
        cb_info *cbi = &(info->event_cb[i]);
        WifiCommand *cmd = (WifiCommand *)cbi->cb_arg;
        ALOGI("Command left in event_cb %p:%s", cmd, (cmd ? cmd->getType() : ""));
    }

    while (info->num_cmd > bad_commands) {
        int num_cmd = info->num_cmd;
        cmd_info *cmdi = &(info->cmd[bad_commands]);
        WifiCommand *cmd = cmdi->cmd;
        if (cmd != NULL) {
            ALOGI("Cancelling command %p:%s", cmd, cmd->getType());
            pthread_mutex_unlock(&info->cb_lock);
            cmd->cancel();
            pthread_mutex_lock(&info->cb_lock);
            if (num_cmd == info->num_cmd) {
                ALOGI("Cancelling command %p:%s did not work", cmd, cmd->getType());
                bad_commands++;
            }
            /* release reference added when command is saved */
            cmd->releaseRef();
        }
    }

    for (int i = 0; i < info->num_event_cb; i++) {
        cb_info *cbi = &(info->event_cb[i]);
        WifiCommand *cmd = (WifiCommand *)cbi->cb_arg;
        ALOGE("Leaked command %p", cmd);
    }
    pthread_mutex_unlock(&info->cb_lock);
    internal_cleaned_up_handler(handle);
}

static int internal_pollin_handler(wifi_handle handle)
{
    hal_info *info = getHalInfo(handle);
    struct nl_cb *cb = nl_socket_get_cb(info->event_sock);
    int res = nl_recvmsgs(info->event_sock, cb);
    nl_cb_put(cb);
    return res;
}

/* Run event handler */
void wifi_event_loop(wifi_handle handle)
{
    hal_info *info = getHalInfo(handle);
    if (info->in_event_loop) {
        return;
    } else {
        info->in_event_loop = true;
    }

    pollfd pfd[2];
    memset(&pfd[0], 0, sizeof(pollfd) * 2);

    pfd[0].fd = nl_socket_get_fd(info->event_sock);
    pfd[0].events = POLLIN;
    pfd[1].fd = info->cleanup_socks[1];
    pfd[1].events = POLLIN;

    char buf[2048];

    do {
        int timeout = -1;                   /* Infinite timeout */
        pfd[0].revents = 0;
        pfd[1].revents = 0;
        int result = TEMP_FAILURE_RETRY(poll(pfd, 2, timeout));
        if (result < 0) {
            /* poll error: retry */
        } else if (pfd[0].revents & POLLERR) {
            ALOGE("POLL Error; error no = %d (%s)", errno, strerror(errno));
            ssize_t result2 = TEMP_FAILURE_RETRY(read(pfd[0].fd, buf, sizeof(buf)));
            ALOGE("Read after POLL returned %zd, error no = %d (%s)", result2,
                  errno, strerror(errno));
        } else if (pfd[0].revents & POLLHUP) {
            ALOGE("Remote side hung up");
            break;
        } else if (pfd[0].revents & POLLIN) {
            internal_pollin_handler(handle);
        } else if (pfd[1].revents & POLLIN) {
            memset(buf, 0, sizeof(buf));
            ssize_t result2 = TEMP_FAILURE_RETRY(read(pfd[1].fd, buf, sizeof(buf)));
            ALOGE("%s: Read after POLL returned %zd, error no = %d (%s)", __FUNCTION__,
                   result2, errno, strerror(errno));
            if (strncmp(buf, "Exit", 4) == 0) {
                ALOGD("Got a signal to exit!!!");
                if (TEMP_FAILURE_RETRY(write(pfd[1].fd, "Done", 4)) < 1) {
                    ALOGE("could not write to the cleanup socket");
                }
                break;
            } else {
                ALOGD("Rx'ed %s on the cleanup socket\n", buf);
            }
        } else {
            ALOGE("Unknown event - %0x, %0x", pfd[0].revents, pfd[1].revents);
        }
    } while (!info->clean_up);
    ALOGI("Exit %s", __FUNCTION__);
}

///////////////////////////////////////////////////////////////////////////////////////

static int internal_no_seq_check(struct nl_msg *, void *)
{
    return NL_OK;
}

static int internal_valid_message_handler(nl_msg *msg, void *arg)
{
    wifi_handle handle = (wifi_handle)arg;
    hal_info *info = getHalInfo(handle);

    WifiEvent event(msg);
    int res = event.parse();
    if (res < 0) {
        ALOGE("Failed to parse event: %d", res);
        return NL_SKIP;
    }

    int cmd = event.get_cmd();
    uint32_t vendor_id = 0;
    int subcmd = 0;

    if (cmd == NL80211_CMD_VENDOR) {
        vendor_id = event.get_u32(NL80211_ATTR_VENDOR_ID);
        subcmd = event.get_u32(NL80211_ATTR_VENDOR_SUBCMD);
        ALOGV("event received %s, vendor_id = 0x%0x, subcmd = 0x%0x",
                event.get_cmdString(), vendor_id, subcmd);
    }

    pthread_mutex_lock(&info->cb_lock);

    for (int i = 0; i < info->num_event_cb; i++) {
        if (cmd == info->event_cb[i].nl_cmd) {
            if (cmd == NL80211_CMD_VENDOR
                && ((vendor_id != info->event_cb[i].vendor_id)
                || (subcmd != info->event_cb[i].vendor_subcmd)))
            {
                /* event for a different vendor, ignore it */
                continue;
            }

            cb_info *cbi = &(info->event_cb[i]);
            nl_recvmsg_msg_cb_t cb_func = cbi->cb_func;
            void *cb_arg = cbi->cb_arg;
            WifiCommand *wcmd = (WifiCommand *)cbi->cb_arg;
            if (wcmd != NULL) {
                wcmd->addRef();
            }
            pthread_mutex_unlock(&info->cb_lock);
            if (cb_func)
                (*cb_func)(msg, cb_arg);
            if (wcmd != NULL) {
                wcmd->releaseRef();
            }

            return NL_OK;
        }
    }

    pthread_mutex_unlock(&info->cb_lock);
    return NL_OK;
}

///////////////////////////////////////////////////////////////////////////////////////

class GetMulticastIdCommand : public WifiCommand
{
private:
    const char *mName;
    const char *mGroup;
    int   mId;
public:
    GetMulticastIdCommand(wifi_handle handle, const char *name, const char *group)
        : WifiCommand("GetMulticastIdCommand", handle, 0)
    {
        mName = name;
        mGroup = group;
        mId = -1;
    }

    int getId() {
        return mId;
    }

    virtual int create() {
        int nlctrlFamily = genl_ctrl_resolve(mInfo->cmd_sock, "nlctrl");
        int ret = mMsg.create(nlctrlFamily, CTRL_CMD_GETFAMILY, 0, 0);
        if (ret < 0) {
            return ret;
        }
        ret = mMsg.put_string(CTRL_ATTR_FAMILY_NAME, mName);
        return ret;
    }

    virtual int handleResponse(WifiEvent& reply) {
        struct nlattr **tb = reply.attributes();
        struct nlattr *mcgrp = NULL;
        int i;

        if (!tb[CTRL_ATTR_MCAST_GROUPS]) {
            ALOGI("No multicast groups found");
            return NL_SKIP;
        }

        for_each_attr(mcgrp, tb[CTRL_ATTR_MCAST_GROUPS], i) {
            struct nlattr *tb2[CTRL_ATTR_MCAST_GRP_MAX + 1];
            nla_parse(tb2, CTRL_ATTR_MCAST_GRP_MAX, (nlattr *)nla_data(mcgrp),
                nla_len(mcgrp), NULL);
            if (!tb2[CTRL_ATTR_MCAST_GRP_NAME] || !tb2[CTRL_ATTR_MCAST_GRP_ID]) {
                continue;
            }

            char *grpName = (char *)nla_data(tb2[CTRL_ATTR_MCAST_GRP_NAME]);
            int grpNameLen = nla_len(tb2[CTRL_ATTR_MCAST_GRP_NAME]);

            if (strncmp(grpName, mGroup, grpNameLen) != 0)
                continue;

            mId = nla_get_u32(tb2[CTRL_ATTR_MCAST_GRP_ID]);
            break;
        }

        return NL_SKIP;
    }
};

static int wifi_get_multicast_id(wifi_handle handle, const char *name, const char *group)
{
    GetMulticastIdCommand cmd(handle, name, group);
    int res = cmd.requestResponse();
    if (res < 0)
        return res;
    else
        return cmd.getId();
}

/////////////////////////////////////////////////////////////////////////
/* Interfaces: the factory library counted wlan*, p2p* and ap* netdevs. */

static bool is_wifi_interface(const char *name)
{
    return strncmp(name, "wlan", 4) == 0 || strncmp(name, "p2p", 3) == 0 ||
            strncmp(name, "ap", 2) == 0;
}

static int get_interface(const char *name, interface_info *info)
{
    strlcpy(info->name, name, sizeof(info->name));
    info->id = if_nametoindex(name);
    ALOGI("found an interface : %s, id = %d", name, info->id);
    return WIFI_SUCCESS;
}

static wifi_error wifi_init_interfaces(wifi_handle handle)
{
    hal_info *info = (hal_info *)handle;
    struct dirent *de;

    ALOGI("init wifi interfaces");

    DIR *d = opendir("/sys/class/net");
    if (d == 0)
        return WIFI_ERROR_UNKNOWN;

    int n = 0;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.')
            continue;
        if (is_wifi_interface(de->d_name)) {
            n++;
        }
    }

    closedir(d);

    if (n == 0)
        return WIFI_ERROR_NOT_AVAILABLE;

    d = opendir("/sys/class/net");
    if (d == 0)
        return WIFI_ERROR_UNKNOWN;

    info->interfaces = (interface_info **)malloc(sizeof(interface_info *) * n);
    if (info->interfaces == NULL) {
        closedir(d);
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    int i = 0;
    while ((de = readdir(d)) && i < n) {
        if (de->d_name[0] == '.')
            continue;
        if (is_wifi_interface(de->d_name)) {
            interface_info *ifinfo = (interface_info *)malloc(sizeof(interface_info));
            if (ifinfo == NULL || get_interface(de->d_name, ifinfo) != WIFI_SUCCESS) {
                free(ifinfo);
                continue;
            }
            ifinfo->handle = handle;
            info->interfaces[i] = ifinfo;
            i++;
        }
    }

    closedir(d);

    info->num_interfaces = i;
    return WIFI_SUCCESS;
}

wifi_error wifi_get_ifaces(wifi_handle handle, int *num, wifi_interface_handle **interfaces)
{
    hal_info *info = (hal_info *)handle;

    *interfaces = (wifi_interface_handle *)info->interfaces;
    *num = info->num_interfaces;

    return WIFI_SUCCESS;
}

wifi_error wifi_get_iface_name(wifi_interface_handle handle, char *name, size_t size)
{
    interface_info *info = (interface_info *)handle;
    strlcpy(name, info->name, size);
    return WIFI_SUCCESS;
}

/////////////////////////////////////////////////////////////////////////
/* Feature set: the driver replies with a 64-bit word without an attribute
 * header; the HAL's feature_set is 32 bits, so the low word is taken
 * (little-endian), as the factory library did. */

class GetFeatureSetCommand : public WifiCommand {
private:
    feature_set *mSet;
public:
    GetFeatureSetCommand(wifi_interface_handle handle, feature_set *set)
        : WifiCommand("GetFeatureSetCommand", handle, 0), mSet(set) {
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_GET_FEATURE_SET);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
        }
        return ret;
    }

protected:
    virtual int handleResponse(WifiEvent& reply) {
        ALOGV("In GetFeatureSetCommand::handleResponse");

        if (reply.get_cmd() != NL80211_CMD_VENDOR) {
            ALOGD("Ignoring reply with cmd = %d", reply.get_cmd());
            return NL_SKIP;
        }

        void *data = reply.get_vendor_data();
        int len = reply.get_vendor_data_len();
        if (data == NULL || len <= 0) {
            ALOGE("No vendor data in GetFeatureSetCommand response, ignore it");
            return NL_SKIP;
        }

        if (mSet == NULL) {
            ALOGE("feature_set pointer is not set");
            return NL_SKIP;
        }
        memcpy(mSet, data, min(len, (int)sizeof(*mSet)));
        ALOGI("feature_set=0x%x", *mSet);
        return NL_OK;
    }
};

wifi_error wifi_get_supported_feature_set(wifi_interface_handle handle, feature_set *set)
{
    GetFeatureSetCommand command(handle, set);
    return (wifi_error) command.requestResponse();
}

/////////////////////////////////////////////////////////////////////////

class GetChannelListCommand : public WifiCommand {
private:
    int mBand;
    int mMaxChannels;
    wifi_channel *mChannels;
    int *mNumChannels;
public:
    GetChannelListCommand(wifi_interface_handle handle, int band, int max_channels,
            wifi_channel *channels, int *num_channels)
        : WifiCommand("GetChannelListCommand", handle, 0), mBand(band),
          mMaxChannels(max_channels), mChannels(channels), mNumChannels(num_channels) {
    }

    virtual int create() {
        ALOGV("In GetChannelList::mBand=%d", mBand);
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_GET_CHANNEL_LIST);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }
        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        ret = mMsg.put_u32(WIFI_ATTRIBUTE_BAND, mBand);
        if (ret < 0) {
            return ret;
        }
        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }

protected:
    virtual int handleResponse(WifiEvent& reply) {
        if (reply.get_cmd() != NL80211_CMD_VENDOR) {
            ALOGD("Ignoring reply with cmd = %d", reply.get_cmd());
            return NL_SKIP;
        }

        nlattr *vendor_data = reply.get_attribute(NL80211_ATTR_VENDOR_DATA);
        int len = reply.get_vendor_data_len();
        if (vendor_data == NULL || len == 0) {
            ALOGE("No vendor data in GetChannelList response, ignore it");
            return NL_SKIP;
        }

        int num_channels = 0;
        for (nl_iterator it(vendor_data); it.has_next(); it.next()) {
            if (it.get_type() == WIFI_ATTRIBUTE_NUM_CHANNELS) {
                num_channels = it.get_u32();
            } else if (it.get_type() == WIFI_ATTRIBUTE_CHANNEL_LIST) {
                int n = min(num_channels, mMaxChannels);
                n = min(n, (int)(it.get_len() / sizeof(wifi_channel)));
                if (n < 0) {
                    n = 0;
                }
                memcpy(mChannels, it.get_data(), sizeof(wifi_channel) * n);
                *mNumChannels = n;
            } else {
                ALOGW("Ignore invalid attribute type = %d, size = %d",
                        it.get_type(), it.get_len());
            }
        }
        ALOGD("Get channel list with %d channels", *mNumChannels);
        return NL_OK;
    }
};

wifi_error wifi_get_valid_channels(wifi_interface_handle handle, int band, int max_channels,
        wifi_channel *channels, int *num_channels)
{
    if (channels == NULL || num_channels == NULL || max_channels < 0) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *num_channels = 0;
    GetChannelListCommand command(handle, band, max_channels, channels, num_channels);
    return (wifi_error) command.requestResponse();
}

/////////////////////////////////////////////////////////////////////////

class SetCountryCodeCommand : public WifiCommand {
private:
    const char *mCountryCode;
public:
    SetCountryCodeCommand(wifi_interface_handle handle, const char *country_code)
        : WifiCommand("SetCountryCodeCommand", handle, 0), mCountryCode(country_code) {
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_SET_COUNTRY_CODE);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        ret = mMsg.put_string(WIFI_ATTRIBUTE_COUNTRY_CODE, mCountryCode);
        if (ret < 0) {
            return ret;
        }

        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }
};

wifi_error wifi_set_country_code(wifi_interface_handle handle, const char *country_code)
{
    if (country_code == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    SetCountryCodeCommand command(handle, country_code);
    return (wifi_error) command.requestResponse();
}

/////////////////////////////////////////////////////////////////////////

class SetScanMacOuiCommand : public WifiCommand {
private:
    byte *mOui;
public:
    SetScanMacOuiCommand(wifi_interface_handle handle, oui scan_oui)
        : WifiCommand("SetScanMacOuiCommand", handle, 0), mOui(scan_oui) {
    }

    virtual int create() {
        ALOGD("Set scan mac oui");
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_SET_PNO_RANDOM_MAC_OUI);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        ret = mMsg.put(WIFI_ATTRIBUTE_PNO_RANDOM_MAC_OUI, mOui, DOT11_OUI_LEN);
        if (ret < 0) {
            return ret;
        }

        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }
};

wifi_error wifi_set_scanning_mac_oui(wifi_interface_handle handle, oui scan_oui)
{
    SetScanMacOuiCommand command(handle, scan_oui);
    return (wifi_error) command.requestResponse();
}

/////////////////////////////////////////////////////////////////////////
/* RSSI monitor. The driver's event carries one attribute of type
 * WIFI_EVENT_RSSI_MONITOR holding struct mtk_rssi_monitor_event. */

class SetRSSIMonitorCommand : public WifiCommand {
private:
    s8 mMax_rssi;
    s8 mMin_rssi;
    wifi_rssi_event_handler mHandler;
public:
    SetRSSIMonitorCommand(wifi_request_id id, wifi_interface_handle handle,
                s8 max_rssi, s8 min_rssi, wifi_rssi_event_handler eh)
        : WifiCommand("SetRSSIMonitorCommand", handle, id), mMax_rssi(max_rssi),
          mMin_rssi(min_rssi), mHandler(eh) {
    }

    int createRequest(WifiRequest& request, int enable) {
        int result = request.create(GOOGLE_OUI, WIFI_SUBCMD_SET_RSSI_MONITOR);
        if (result < 0) {
            return result;
        }

        ALOGD("set RSSI Monitor, mMax_rssi=%d, mMin_rssi=%d, enable=%d",
                mMax_rssi, mMin_rssi, enable);
        nlattr *data = request.attr_start(NL80211_ATTR_VENDOR_DATA);
        result = request.put_u32(WIFI_ATTRIBUTE_MAX_RSSI, (enable ? mMax_rssi : 0));
        if (result < 0) {
            return result;
        }
        result = request.put_u32(WIFI_ATTRIBUTE_MIN_RSSI, (enable ? mMin_rssi : 0));
        if (result < 0) {
            return result;
        }
        result = request.put_u32(WIFI_ATTRIBUTE_RSSI_MONITOR_START, enable);
        if (result < 0) {
            return result;
        }
        request.attr_end(data);
        return result;
    }

    int start() {
        WifiRequest request(familyId(), ifaceId());
        int result = createRequest(request, 1);
        if (result < 0) {
            ALOGE("Failed to create request, result=%d", result);
            return result;
        }
        result = requestResponse(request);
        if (result < 0) {
            ALOGE("Failed to set RSSI Monitor, result=%d", result);
            return result;
        }
        ALOGI("Successfully set RSSI monitoring");
        result = registerVendorHandler(GOOGLE_OUI, WIFI_EVENT_RSSI_MONITOR);
        if (result < 0) {
            unregisterVendorHandler(GOOGLE_OUI, WIFI_EVENT_RSSI_MONITOR);
            return result;
        }
        ALOGI("Done!");
        return result;
    }

    virtual int cancel() {
        WifiRequest request(familyId(), ifaceId());
        int result = createRequest(request, 0);
        if (result != WIFI_SUCCESS) {
            ALOGE("Failed to create request, result=%d", result);
        } else {
            result = requestResponse(request);
            if (result != WIFI_SUCCESS) {
                ALOGE("Failed to stop RSSI monitoring, result=%d", result);
            }
        }
        unregisterVendorHandler(GOOGLE_OUI, WIFI_EVENT_RSSI_MONITOR);
        return WIFI_SUCCESS;
    }

    virtual int handleResponse(WifiEvent&) {
        /* Nothing to do on response! */
        return NL_SKIP;
    }

    virtual int handleEvent(WifiEvent& event) {
        ALOGI("Got a RSSI monitor event");

        nlattr *vendor_data = event.get_attribute(NL80211_ATTR_VENDOR_DATA);
        if (vendor_data == NULL || nla_len(vendor_data) == 0) {
            ALOGI("RSSI monitor: No data");
            return NL_SKIP;
        }

        nlattr *attr = (nlattr *)nla_data(vendor_data);
        if (nla_len(vendor_data) < NLA_HDRLEN || nla_type(attr) != WIFI_EVENT_RSSI_MONITOR ||
                nla_len(attr) < (int)sizeof(struct mtk_rssi_monitor_event)) {
            ALOGI("RSSI monitor: No data");
            return NL_SKIP;
        }

        const struct mtk_rssi_monitor_event *data =
                (const struct mtk_rssi_monitor_event *)nla_data(attr);
        ALOGD("data: version=%d, cur_rssi=%d BSSID=%02x:%02x:%02x:%02x:%02x:%02x",
                data->version, data->rssi, data->bssid[0], data->bssid[1], data->bssid[2],
                data->bssid[3], data->bssid[4], data->bssid[5]);

        if (data->version != MTK_RSSI_MONITOR_EVT_VERSION) {
            ALOGE("Event version mismatch %d, expected %d", data->version,
                    MTK_RSSI_MONITOR_EVT_VERSION);
            return NL_SKIP;
        }

        if (mHandler.on_rssi_threshold_breached) {
            mac_addr bssid;
            memcpy(bssid, data->bssid, sizeof(bssid));
            (*mHandler.on_rssi_threshold_breached)(id(), bssid, data->rssi);
        } else {
            ALOGW("No RSSI monitor handler registered");
        }

        return NL_SKIP;
    }
};

static wifi_error wifi_start_rssi_monitoring(wifi_request_id id, wifi_interface_handle iface,
        s8 max_rssi, s8 min_rssi, wifi_rssi_event_handler eh)
{
    ALOGD("Start RSSI monitoring %d", id);
    wifi_handle handle = getWifiHandle(iface);
    SetRSSIMonitorCommand *cmd = new SetRSSIMonitorCommand(id, iface, max_rssi, min_rssi, eh);
    NULL_CHECK_RETURN(cmd, "memory allocation failure", WIFI_ERROR_OUT_OF_MEMORY);
    wifi_error result = wifi_register_cmd(handle, id, cmd);
    if (result != WIFI_SUCCESS) {
        cmd->releaseRef();
        return result;
    }
    result = (wifi_error)cmd->start();
    if (result != WIFI_SUCCESS) {
        wifi_unregister_cmd(handle, id);
        cmd->releaseRef();
        return result;
    }
    return result;
}

static wifi_error wifi_stop_rssi_monitoring(wifi_request_id id, wifi_interface_handle iface)
{
    ALOGD("Stopping RSSI monitoring %d", id);

    if (id == -1) {
        wifi_rssi_event_handler handler;
        memset(&handler, 0, sizeof(handler));
        SetRSSIMonitorCommand *cmd = new SetRSSIMonitorCommand(id, iface, 0, 0, handler);
        NULL_CHECK_RETURN(cmd, "memory allocation failure", WIFI_ERROR_OUT_OF_MEMORY);
        cmd->cancel();
        cmd->releaseRef();
        return WIFI_SUCCESS;
    }
    return wifi_cancel_cmd(id, iface);
}

/////////////////////////////////////////////////////////////////////////
/* Driver and firmware version: the driver replies with the string and no
 * attribute header. */

typedef enum {
    GET_FW_VER,
    GET_DRV_VER,
} GetVersionType;

class DebugCommand : public WifiCommand {
private:
    char *mBuff;
    int *mBuffSize;
    GetVersionType mType;
public:
    DebugCommand(wifi_interface_handle iface, char *buffer, int *buffer_size,
            GetVersionType type)
        : WifiCommand("DebugCommand", iface, 0), mBuff(buffer), mBuffSize(buffer_size),
          mType(type) {
        memset(mBuff, 0, *mBuffSize);
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, LOGGER_GET_VER);
        if (ret < 0) {
            ALOGE("Failed to create debug request; result = %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        /* The driver reads only the attribute type. */
        ret = mMsg.put(mType == GET_FW_VER ? LOGGER_ATTRIBUTE_FW_VER
                                           : LOGGER_ATTRIBUTE_DRIVER_VER, mBuff, 0);
        if (ret < 0) {
            ALOGE("Failed to put get drv version request; result = %d", ret);
            return ret;
        }
        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }

protected:
    virtual int handleResponse(WifiEvent& reply) {
        ALOGD("In DebugCommand::handleResponse");

        if (reply.get_cmd() != NL80211_CMD_VENDOR) {
            ALOGD("Ignoring reply with cmd = %d", reply.get_cmd());
            return NL_SKIP;
        }

        void *data = reply.get_vendor_data();
        int len = reply.get_vendor_data_len();
        if (data == NULL || len <= 0) {
            return NL_SKIP;
        }

        ALOGD("len = %d, expected len = %d", len, *mBuffSize);
        /* Keep the string terminated: the buffer was zeroed and at most
         * size - 1 bytes are copied. */
        int n = min(len, *mBuffSize - 1);
        memcpy(mBuff, data, n);
        *mBuffSize = n;
        return NL_OK;
    }
};

static wifi_error get_version(wifi_interface_handle iface, char *buffer, int buffer_size,
        GetVersionType type)
{
    if (buffer == NULL || buffer_size <= 0) {
        ALOGE("%s version buffer NULL", type == GET_FW_VER ? "Firmware" : "Driver");
        return WIFI_ERROR_INVALID_ARGS;
    }
    DebugCommand cmd(iface, buffer, &buffer_size, type);
    return (wifi_error) cmd.requestResponse();
}

wifi_error wifi_get_firmware_version(wifi_interface_handle iface, char *buffer, int buffer_size)
{
    return get_version(iface, buffer, buffer_size, GET_FW_VER);
}

wifi_error wifi_get_driver_version(wifi_interface_handle iface, char *buffer, int buffer_size)
{
    return get_version(iface, buffer, buffer_size, GET_DRV_VER);
}

/////////////////////////////////////////////////////////////////////////
/* Packet keep-alive offload. */

typedef enum {
    START_MKEEP_ALIVE,
    STOP_MKEEP_ALIVE,
} KeepAliveCmdType;

class MKeepAliveCommand : public WifiCommand {
private:
    u8 mIndex;
    u8 *mIpPkt;
    u16 mIpPktLen;
    u8 *mSrcMacAddr;
    u8 *mDstMacAddr;
    u32 mPeriodMsec;
    KeepAliveCmdType mType;
public:
    MKeepAliveCommand(wifi_interface_handle iface, u8 index, u8 *ip_packet, u16 ip_packet_len,
            u8 *src_mac_addr, u8 *dst_mac_addr, u32 period_msec, KeepAliveCmdType type)
        : WifiCommand("MKeepAliveCommand", iface, 0), mIndex(index), mIpPkt(ip_packet),
          mIpPktLen(ip_packet_len), mSrcMacAddr(src_mac_addr), mDstMacAddr(dst_mac_addr),
          mPeriodMsec(period_msec), mType(type) {
    }

    MKeepAliveCommand(wifi_interface_handle iface, u8 index, KeepAliveCmdType type)
        : WifiCommand("MKeepAliveCommand", iface, 0), mIndex(index), mIpPkt(NULL),
          mIpPktLen(0), mSrcMacAddr(NULL), mDstMacAddr(NULL), mPeriodMsec(0), mType(type) {
    }

    virtual int create() {
        int result;

        if (mType == START_MKEEP_ALIVE) {
            result = mMsg.create(GOOGLE_OUI, WIFI_OFFLOAD_START_MKEEP_ALIVE);
            if (result < 0) {
                ALOGE("Failed to create start keep alive request; result = %d", result);
                return result;
            }

            nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);

            result = mMsg.put_u8(MKEEP_ALIVE_ATTRIBUTE_ID, mIndex);
            if (result < 0) {
                ALOGE("Failed to put id request; result = %d", result);
                return result;
            }
            result = mMsg.put_u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, mIpPktLen);
            if (result < 0) {
                ALOGE("Failed to put ip pkt len request; result = %d", result);
                return result;
            }
            result = mMsg.put(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, mIpPkt, mIpPktLen);
            if (result < 0) {
                ALOGE("Failed to put ip pkt request; result = %d", result);
                return result;
            }
            result = mMsg.put_addr(MKEEP_ALIVE_ATTRIBUTE_SRC_MAC_ADDR, mSrcMacAddr);
            if (result < 0) {
                ALOGE("Failed to put src mac address request; result = %d", result);
                return result;
            }
            result = mMsg.put_addr(MKEEP_ALIVE_ATTRIBUTE_DST_MAC_ADDR, mDstMacAddr);
            if (result < 0) {
                ALOGE("Failed to put dst mac address request; result = %d", result);
                return result;
            }
            result = mMsg.put_u32(MKEEP_ALIVE_ATTRIBUTE_PERIOD_MSEC, mPeriodMsec);
            if (result < 0) {
                ALOGE("Failed to put period request; result = %d", result);
                return result;
            }

            mMsg.attr_end(data);
        } else {
            result = mMsg.create(GOOGLE_OUI, WIFI_OFFLOAD_STOP_MKEEP_ALIVE);
            if (result < 0) {
                ALOGE("Failed to create stop keep alive request; result = %d", result);
                return result;
            }

            nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);

            result = mMsg.put_u8(MKEEP_ALIVE_ATTRIBUTE_ID, mIndex);
            if (result < 0) {
                ALOGE("Failed to put id request; result = %d", result);
                return result;
            }

            mMsg.attr_end(data);
        }
        return WIFI_SUCCESS;
    }

    virtual int handleResponse(WifiEvent& reply) {
        ALOGD("In MKeepAliveCommand::handleResponse");
        if (reply.get_cmd() != NL80211_CMD_VENDOR) {
            ALOGD("Ignoring reply with cmd = %d", reply.get_cmd());
            return NL_SKIP;
        }
        return NL_OK;
    }
};

wifi_error wifi_start_sending_offloaded_packet(wifi_request_id index, wifi_interface_handle iface,
        u16 /* ether_type: not part of the gen4m interface */, u8 *ip_packet, u16 ip_packet_len,
        u8 *src_mac_addr, u8 *dst_mac_addr, u32 period_msec)
{
    if ((index > 0 && index <= N_AVAIL_ID) && (ip_packet != NULL) && (src_mac_addr != NULL)
            && (dst_mac_addr != NULL) && (period_msec > 0)
            && (ip_packet_len <= MTK_MKEEP_ALIVE_IP_PKT_MAX)) {
        ALOGD("Start mkeep_alive command");
        MKeepAliveCommand command(iface, index, ip_packet, ip_packet_len, src_mac_addr,
                dst_mac_addr, period_msec, START_MKEEP_ALIVE);
        return (wifi_error) command.requestResponse();
    }
    ALOGE("Invalid mkeep_alive parameters");
    return WIFI_ERROR_INVALID_ARGS;
}

wifi_error wifi_stop_sending_offloaded_packet(wifi_request_id index, wifi_interface_handle iface)
{
    if (index > 0 && index <= N_AVAIL_ID) {
        MKeepAliveCommand command(iface, index, STOP_MKEEP_ALIVE);
        return (wifi_error) command.requestResponse();
    }
    ALOGE("Invalid mkeep_alive parameters");
    return WIFI_ERROR_INVALID_ARGS;
}

/////////////////////////////////////////////////////////////////////////
/* Transmit power scenario. The driver maps 0..4 to its power tables and
 * UINT_MAX to "no scenario" (gl_vendor.c, set_tx_power_scenario). */

class SelectTxPowerCommand : public WifiCommand {
private:
    int mScenario;
public:
    SelectTxPowerCommand(wifi_interface_handle handle, int scenario)
        : WifiCommand("SelectTxPowerCommand", handle, 0), mScenario(scenario) {
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_SELECT_TX_POWER_SCENARIO);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        ret = mMsg.put_u32(WIFI_ATTRIBUTE_TX_POWER_SCENARIO, (u32)mScenario);
        if (ret < 0) {
            return ret;
        }
        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }

protected:
    virtual int handleResponse(WifiEvent&) {
        return NL_OK;
    }
};

wifi_error wifi_select_tx_power_scenario(wifi_interface_handle handle,
        wifi_power_scenario scenario)
{
    ALOGI("Select tx power scenario %d", scenario);
    SelectTxPowerCommand command(handle, scenario);
    return (wifi_error) command.requestResponse();
}

wifi_error wifi_reset_tx_power_scenario(wifi_interface_handle handle)
{
    ALOGI("Reset tx power scenario");
    SelectTxPowerCommand command(handle, -1);
    return (wifi_error) command.requestResponse();
}

/////////////////////////////////////////////////////////////////////////
/* Firmware roaming. */

class GetRoamingCapabilitiesCommand : public WifiCommand {
private:
    wifi_roaming_capabilities *mCaps;
public:
    GetRoamingCapabilitiesCommand(wifi_interface_handle handle,
            wifi_roaming_capabilities *caps)
        : WifiCommand("GetRoamingCapabilitiesCommand", handle, 0), mCaps(caps) {
        memset(mCaps, 0, sizeof(*mCaps));
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_GET_ROAMING_CAPABILITIES);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
        }
        return ret;
    }

protected:
    virtual int handleResponse(WifiEvent& reply) {
        if (reply.get_cmd() != NL80211_CMD_VENDOR) {
            ALOGD("Ignoring reply with cmd = %d", reply.get_cmd());
            return NL_SKIP;
        }

        nlattr *vendor_data = reply.get_attribute(NL80211_ATTR_VENDOR_DATA);
        int len = reply.get_vendor_data_len();
        if (vendor_data == NULL || len == 0) {
            return NL_SKIP;
        }

        /* Two attributes of the same type: blacklist size, then whitelist
         * size (gl_vendor.c, get_roaming_capabilities). */
        int idx = 0;
        for (nl_iterator it(vendor_data); it.has_next(); it.next()) {
            if (it.get_type() != WIFI_ATTRIBUTE_ROAMING_CAPABILITIES) {
                ALOGW("Ignore invalid attribute type = %d, idx = %d", it.get_type(), idx);
                continue;
            }
            if (idx == 0) {
                mCaps->max_blacklist_size = it.get_u32();
            } else if (idx == 1) {
                mCaps->max_whitelist_size = it.get_u32();
            }
            idx++;
        }
        return NL_OK;
    }
};

wifi_error wifi_get_roaming_capabilities(wifi_interface_handle handle,
        wifi_roaming_capabilities *caps)
{
    ALOGD("Get roaming capabilities");
    if (caps == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    GetRoamingCapabilitiesCommand command(handle, caps);
    return (wifi_error) command.requestResponse();
}

class ConfigRoamingCommand : public WifiCommand {
private:
    wifi_roaming_config *mConfig;
public:
    ConfigRoamingCommand(wifi_interface_handle handle, wifi_roaming_config *config)
        : WifiCommand("ConfigRoamingCommand", handle, 0), mConfig(config) {
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_CONFIG_ROAMING);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);

        ret = mMsg.put_u32(WIFI_ATTRIBUTE_ROAMING_BLACKLIST_NUM, mConfig->num_blacklist_bssid);
        if (ret < 0) {
            return ret;
        }
        for (u32 i = 0; i < mConfig->num_blacklist_bssid; i++) {
            const u8 *b = mConfig->blacklist_bssid[i];
            ALOGI("Blacklist BSSID[%d] %02x:%02x:%02x:%02x:%02x:%02x", i,
                    b[0], b[1], b[2], b[3], b[4], b[5]);
            ret = mMsg.put(WIFI_ATTRIBUTE_ROAMING_BLACKLIST_BSSID, (void *)b, sizeof(mac_addr));
            if (ret < 0) {
                return ret;
            }
        }

        ret = mMsg.put_u32(WIFI_ATTRIBUTE_ROAMING_WHITELIST_NUM, mConfig->num_whitelist_ssid);
        if (ret < 0) {
            return ret;
        }
        for (u32 i = 0; i < mConfig->num_whitelist_ssid; i++) {
            char ssid[MAX_SSID_LENGTH + 1];
            u32 len = min(mConfig->whitelist_ssid[i].length, (u32)MAX_SSID_LENGTH);
            memcpy(ssid, mConfig->whitelist_ssid[i].ssid_str, len);
            ssid[len] = '\0';
            ALOGI("Whitelist ssid[%d] : %s", i, ssid);
            ret = mMsg.put(WIFI_ATTRIBUTE_ROAMING_WHITELIST_SSID, ssid, len + 1);
            if (ret < 0) {
                return ret;
            }
        }

        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }

protected:
    virtual int handleResponse(WifiEvent&) {
        ALOGD("ConfigRoamingCommand complete!");
        return NL_OK;
    }
};

wifi_error wifi_configure_roaming(wifi_interface_handle handle, wifi_roaming_config *config)
{
    ALOGI("[WIFI HAL] Configure roaming");
    if (config == NULL) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    if (config->num_blacklist_bssid > MAX_BLACKLIST_BSSID) {
        ALOGE("%s: Number of blacklist bssids(%d) provided is more than maximum blacklist "
                "bssids(%d) supported", __FUNCTION__, config->num_blacklist_bssid,
                MAX_BLACKLIST_BSSID);
        return WIFI_ERROR_INVALID_ARGS;
    }
    if (config->num_whitelist_ssid > MAX_WHITELIST_SSID) {
        ALOGE("%s: Number of whitelist ssid(%d) provided is more than maximum whitelist "
                "ssids(%d) supported", __FUNCTION__, config->num_whitelist_ssid,
                MAX_WHITELIST_SSID);
        return WIFI_ERROR_INVALID_ARGS;
    }
    ConfigRoamingCommand command(handle, config);
    wifi_error result = (wifi_error) command.requestResponse();
    if (result != WIFI_SUCCESS) {
        ALOGE("[WIFI HAL]Failed to configure roaming, result=%d", result);
    }
    return result;
}

class EnableRoamingCommand : public WifiCommand {
private:
    fw_roaming_state_t mState;
public:
    EnableRoamingCommand(wifi_interface_handle handle, fw_roaming_state_t state)
        : WifiCommand("EnableRoamingCommand", handle, 0), mState(state) {
    }

    virtual int create() {
        int ret = mMsg.create(GOOGLE_OUI, WIFI_SUBCMD_ENABLE_ROAMING);
        if (ret < 0) {
            ALOGE("Can't create message to send to driver - %d", ret);
            return ret;
        }

        nlattr *data = mMsg.attr_start(NL80211_ATTR_VENDOR_DATA);
        ret = mMsg.put_u32(WIFI_ATTRIBUTE_ROAMING_STATE, mState);
        if (ret < 0) {
            return ret;
        }
        mMsg.attr_end(data);
        return WIFI_SUCCESS;
    }

protected:
    virtual int handleResponse(WifiEvent&) {
        return NL_OK;
    }
};

wifi_error wifi_enable_firmware_roaming(wifi_interface_handle handle, fw_roaming_state_t state)
{
    ALOGI("Enable roaming %d", state);
    EnableRoamingCommand command(handle, state);
    return (wifi_error) command.requestResponse();
}
