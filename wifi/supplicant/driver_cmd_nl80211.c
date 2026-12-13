/*
 * wpa_supplicant driver commands for the MediaTek gen4m Wi-Fi driver
 * (LOKMAT APPLLP 5 MAX, C17S).
 *
 * Copyright (c) 2026, Black Boxx
 *
 * Structure follows the AOSP Broadcom library
 * hardware/broadcom/wlan/bcmdhd/wpa_supplicant_8_lib/driver_cmd_nl80211.c.
 * The driver interfaces are those of the gen4m source
 * (connectivity-wlan-core-gen4m, see README.md).
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#include "includes.h"
#include <sys/ioctl.h>
#include <net/if.h>
#include <netlink/msg.h>
#include <netlink/attr.h>

#include "common.h"
#include "linux_ioctl.h"
#include "driver_nl80211.h"
#include "android_drv.h"
#include "wpa_supplicant_i.h"

/*
 * Private command block of the gen4m driver: struct priv_driver_cmd_s,
 * os/linux/gl_wext_priv.c:302, with PRIV_CMD_SIZE 512 (gl_wext_priv.c:218).
 * The driver reads it on SIOCDEVPRIVATE + 1 (gl_init.c:1077, gl_p2p.c:1991;
 * priv_support_driver_cmd, gl_wext_priv.c:13394) and writes nothing back.
 */
#define GEN4M_PRIV_CMD_SIZE 512

struct gen4m_priv_cmd {
	char buf[GEN4M_PRIV_CMD_SIZE];
	int used_len;
	int total_len;
};

/*
 * nl80211 test mode block of the gen4m P2P driver
 * (mtk_p2p_cfg80211_testmode_cmd, os/linux/gl_p2p_cfg80211.c:3343):
 * struct NL80211_DRIVER_TEST_PARAMS (os/linux/include/gl_p2p_os.h:263), with
 * 0x01 in the top byte of the index for the current format and index 1 for
 * the P2P parameter commands (mtk_p2p_cfg80211_testmode_p2p_sigma_cmd,
 * gl_p2p_cfg80211.c:3775).
 */
#define GEN4M_TESTMODE_P2P_PARAM	0x01000001
#define GEN4M_P2P_PARAM_NOA		4	/* count, interval, duration */
#define GEN4M_P2P_PARAM_OPPPS		107	/* CT window, bit 7 enables */

struct gen4m_testmode_hdr {
	u32 index;
	u32 buflen;
};

struct gen4m_p2p_param {
	struct gen4m_testmode_hdr hdr;
	u32 idx;
	u32 value;
};

struct gen4m_p2p_noa_param {
	struct gen4m_testmode_hdr hdr;
	u32 idx;
	u32 value;
	u32 count;
	u32 interval;
	u32 duration;
};

static int gen4m_testmode(struct i802_bss *bss, void *data, size_t len)
{
	struct nl_msg *msg;

	msg = nl80211_bss_msg(bss, 0, NL80211_CMD_TESTMODE);
	if (!msg || nla_put(msg, NL80211_ATTR_TESTDATA, len, data)) {
		nlmsg_free(msg);
		return -1;
	}
	return send_and_recv_msgs(bss->drv, msg, NULL, NULL);
}

static void notify_channel_list_change(void *ctx, const char *cmd)
{
	union wpa_event_data event;

	if (os_strncasecmp(cmd, "COUNTRY", 7) != 0 &&
	    os_strncasecmp(cmd, "SETBAND", 7) != 0)
		return;

	os_memset(&event, 0, sizeof(event));
	event.channel_list_changed.initiator = REGDOM_SET_BY_USER;
	if (os_strncasecmp(cmd, "COUNTRY", 7) == 0) {
		event.channel_list_changed.type = REGDOM_TYPE_COUNTRY;
		if (os_strlen(cmd) > 9) {
			event.channel_list_changed.alpha2[0] = cmd[8];
			event.channel_list_changed.alpha2[1] = cmd[9];
		}
	} else {
		event.channel_list_changed.type = REGDOM_TYPE_UNKNOWN;
	}
	wpa_supplicant_event(ctx, EVENT_CHANNEL_LIST_CHANGED, &event);
}

int wpa_driver_nl80211_driver_cmd(void *priv, char *cmd, char *buf,
				  size_t buf_len)
{
	struct i802_bss *bss = priv;
	struct wpa_driver_nl80211_data *drv = bss->drv;
	struct gen4m_priv_cmd priv_cmd;
	struct ifreq ifr;
	size_t len;

	if (os_strcasecmp(cmd, "STOP") == 0) {
		linux_set_iface_flags(drv->global->ioctl_sock, bss->ifname, 0);
		wpa_msg(drv->ctx, MSG_INFO, WPA_EVENT_DRIVER_STATE "STOPPED");
		return 0;
	}
	if (os_strcasecmp(cmd, "START") == 0) {
		linux_set_iface_flags(drv->global->ioctl_sock, bss->ifname, 1);
		wpa_msg(drv->ctx, MSG_INFO, WPA_EVENT_DRIVER_STATE "STARTED");
		return 0;
	}
	if (os_strcasecmp(cmd, "MACADDR") == 0) {
		u8 macaddr[ETH_ALEN] = {};

		if (linux_get_ifhwaddr(drv->global->ioctl_sock, bss->ifname,
				       macaddr))
			return -1;
		return os_snprintf(buf, buf_len, "Macaddr = " MACSTR "\n",
				   MAC2STR(macaddr));
	}

	len = os_strlen(cmd);
	if (len >= GEN4M_PRIV_CMD_SIZE) {
		wpa_printf(MSG_ERROR, "%s: command longer than %d bytes",
			   __func__, GEN4M_PRIV_CMD_SIZE - 1);
		return -1;
	}

	os_memset(&priv_cmd, 0, sizeof(priv_cmd));
	os_memcpy(priv_cmd.buf, cmd, len + 1);
	priv_cmd.used_len = len + 1;
	priv_cmd.total_len = GEN4M_PRIV_CMD_SIZE;

	os_memset(&ifr, 0, sizeof(ifr));
	os_strlcpy(ifr.ifr_name, bss->ifname, IFNAMSIZ);
	ifr.ifr_data = (void *) &priv_cmd;

	if (ioctl(drv->global->ioctl_sock, SIOCDEVPRIVATE + 1, &ifr) < 0) {
		wpa_printf(MSG_ERROR, "%s: %s on %s failed: %s", __func__,
			   cmd, bss->ifname, strerror(errno));
		return -1;
	}

	notify_channel_list_change(drv->ctx, cmd);
	/* The driver returns no reply text through this interface. */
	if (buf_len > 0)
		buf[0] = '\0';
	return 0;
}

/*
 * P2P GO notice of absence. The supplicant's start time is passed as the
 * interval, as the factory supplicant did (see README.md).
 */
int wpa_driver_set_p2p_noa(void *priv, u8 count, int start, int duration)
{
	struct gen4m_p2p_noa_param p;

	os_memset(&p, 0, sizeof(p));
	p.hdr.index = GEN4M_TESTMODE_P2P_PARAM;
	p.hdr.buflen = sizeof(p);
	p.idx = GEN4M_P2P_PARAM_NOA;
	p.count = count;
	p.interval = start;
	p.duration = duration;
	wpa_printf(MSG_DEBUG, "P2P: set NoA count=%u start=%d duration=%d",
		   count, start, duration);
	return gen4m_testmode(priv, &p, sizeof(p));
}

/* The driver has no read-back of the NoA attribute. */
int wpa_driver_get_p2p_noa(void *priv, u8 *buf, size_t len)
{
	return 0;
}

/*
 * P2P GO opportunistic power save: the CT window, with bit 7 set unless
 * opp_ps is 0, as the factory supplicant sent it. Legacy power save is set
 * by nl80211_set_p2p_powersave() itself (NL80211_CMD_SET_POWER_SAVE).
 */
int wpa_driver_set_p2p_ps(void *priv, int legacy_ps, int opp_ps, int ctwindow)
{
	struct gen4m_p2p_param p;

	os_memset(&p, 0, sizeof(p));
	p.hdr.index = GEN4M_TESTMODE_P2P_PARAM;
	p.hdr.buflen = sizeof(p);
	p.idx = GEN4M_P2P_PARAM_OPPPS;
	p.value = opp_ps ? ((u32) ctwindow | 0x80) : (u32) ctwindow;
	wpa_printf(MSG_DEBUG, "P2P: set opportunistic PS 0x%x", p.value);
	return gen4m_testmode(priv, &p, sizeof(p));
}

/* WPS and P2P IEs reach gen4m in the nl80211 beacon and probe data. */
int wpa_driver_set_ap_wps_p2p_ie(void *priv, const struct wpabuf *beacon,
				 const struct wpabuf *proberesp,
				 const struct wpabuf *assocresp)
{
	return 0;
}
