# Wi-Fi

The Wi-Fi HAL, wpa_supplicant and hostapd are built from source; no factory
Wi-Fi executable or library is installed. The factory files below are listed in
the vendor tree's `exclusions.json`. `/odm` carries no file. The factory
supplicant configuration (`/vendor/etc/wifi/wpa_supplicant.conf`,
`wpa_supplicant_overlay.conf`, `p2p_supplicant_overlay.conf`) is carried as
factory data by the vendor tree.

| Factory file | sha256 |
| --- | --- |
| `/vendor/lib64/libwifi-hal.so` | `6c01ad4ca4eee20ddf1ad21abcb7b6069405b7f702a3edbcf79f94dbbd58fefa` |
| `/vendor/bin/hw/android.hardware.wifi@1.0-service-lazy-mediatek` | `e3cebe504789d4a83b10b7d4b015b70f27fa05543d6eb21e11cc979bdae95e6d` |
| `/vendor/bin/hw/wpa_supplicant` | `8193f9efb926f05a42e74480947bb886cfc352b4f4ee76a2829215a42bc0d576` |
| `/vendor/lib64/libwapi.so` | `697678d7b553c8866399fe616796fff9f3c1f10f0b03b007f07e47d233c19805` |
| `/vendor/lib64/vendor.mediatek.hardware.wifi.supplicant@2.0.so` | `7d9688e5e6e51dd66134a78735db8f4d4b446e14742a37a31e6f9e087925d7c5` |
| `/vendor/lib64/vendor.mediatek.hardware.wifi.supplicant@2.1.so` | `b92af170640e68cd930f44857c5cf4052e0a91a8e37058fe2609214d7ff1e73e` |

`libwapi.so` gave the factory supplicant WAPI; the AOSP 10 framework has no
WAPI network type. The `vendor.mediatek.hardware.wifi.supplicant` 2.0/2.1
interface was served only by the factory supplicant for the MediaTek framework.

## hal/: libwifi-hal-mt66xx

AOSP `libwifi-hal` (`frameworks/opt/net/wifi/libwifi_hal/Android.mk`) links the
whole static library `libwifi-hal-mt66xx` when `BOARD_WLAN_DEVICE := MediaTek`.
AOSP 10 has no source for it; this directory is that library.

Files copied unchanged from `hardware/broadcom/wlan` at
`db361048ed45f6cddc26d9db5311d5e58c6abd89`, `bcmdhd/wifi_hal/`:

| File | sha256 |
| --- | --- |
| `common.cpp` | `c0fe12c40d2ccb0bf2d5add4e92fef10b1804d8e7a5aa827646a33e9d810c05e` |
| `cpp_bindings.cpp` | `4feb83c569690e38d2f04c277b33878f8f8ebea602578acb057ae3471489b0c4` |
| `cpp_bindings.h` | `bc71bb7bb0b56a779c33ab995aabd2f41f81d60337f364060efa006718885062` |
| `sync.h` | `9217e4ce59aa9921371646ac6113a48d9b5e9216743643102f167d6cbc452b1c` |

`common.h` is that tree's file (`18035ff5e804f333fefed86059abf630c9f176f761ea04f7d10a926edad7444a`)
with the Broadcom sub-command, event and gscan definitions removed and
`mtk_vendor.h` included. `mtk_vendor.h` holds the gen4m driver's vendor
interface values (`gl_vendor.h` of the driver built for the clean kernel,
`upstream_sources/connectivity-wlan-core-gen4m` at
`fc8fed4e80b2eef6fdaf89a8f204f8fd132e0f00`). `wifi_hal.cpp` is written for this
device: socket setup, event loop and cleanup follow the Broadcom
`wifi_hal.cpp`; the commands speak the gen4m interface.

### Functions offered (the factory library's function table)

Driver commands (all `GOOGLE_OUI`; handlers in the driver's `gl_vendor.c`,
registered in `mtk_wlan_vendor_ops[]`, `gl_init.c:523`):

| HAL function | Sub-command | Driver handler |
| --- | --- | --- |
| `wifi_get_supported_feature_set` | `0x0002` | `gl_vendor.c:1192` |
| `wifi_get_valid_channels` | `0x0001` | `gl_vendor.c:208` |
| `wifi_set_country_code` | `0x0006` | `gl_vendor.c:320` |
| `wifi_set_scanning_mac_oui` | `0x0004` | `gl_vendor.c:361` |
| `wifi_get_driver_version`, `wifi_get_firmware_version` | `0x1401` | `gl_vendor.c:1058` |
| `wifi_start/stop_rssi_monitoring` (event 7) | `0x0007` | `gl_vendor.c:817`, event `gl_vendor.c:1131` |
| `wifi_start/stop_sending_offloaded_packet` | `0x1600`, `0x1601` | `gl_vendor.c:886`, `gl_vendor.c:1003` |
| `wifi_select/reset_tx_power_scenario` | `0x000c` | `gl_vendor.c:1229` |
| `wifi_get_roaming_capabilities` | `0x0008` | `gl_vendor.c:444` |
| `wifi_configure_roaming` | `0x000a` | `gl_vendor.c:496` |
| `wifi_enable_firmware_roaming` | `0x000b` | `gl_vendor.c:601` |

Without a driver command, with the factory library's results:
`wifi_wait_for_driver_ready`, `wifi_get_gscan_capabilities`,
`wifi_set_nodfs_flag`, `wifi_start_logging`, `wifi_set_log_handler`,
`wifi_reset_log_handler`, `wifi_get_ring_data`, `wifi_configure_nd_offload`,
`wifi_get_driver_memory_dump` and `wifi_start_pkt_fate_monitoring` return
success; `wifi_get_ring_buffers_status` reports one zeroed ring named "dummy";
`wifi_get_logger_supported_feature_set`, `wifi_get_tx_pkt_fates`,
`wifi_get_rx_pkt_fates`, `wifi_get_packet_filter_capabilities` and
`wifi_get_wake_reason_stats` report zero. Each of these returns
`WIFI_ERROR_INVALID_ARGS` for a null output pointer, as the factory library.
`wifi_initialize` counts `wlan*`, `p2p*` and `ap*` netdevs and joins the
nl80211 scan, mlme, regulatory and vendor groups, as the factory library.

The factory library also exported the AOSP `wifi_hal_common` driver control,
which AOSP `libwifi-hal` builds from the `BoardConfig.mk` values
(`WIFI_DRIVER_STATE_CTRL_PARAM` and `WIFI_DRIVER_FW_PATH_PARAM` on
`/dev/wmtWifi`).

## service/: android.hardware.wifi@1.0-service-lazy.c17s

A copy of AOSP `hardware/interfaces/wifi/1.3/default` at
`181998c1ed1fe27e86c835ca40ff9d07a4530f9e` (sources and the lazy init script;
the unit tests and the non-lazy daemon are not copied). Every file is
unchanged except `wifi_chip.cpp`, where `allocateApIfaceName()` returns `ap0`
with the factory service's log line. The factory service is this AOSP service
with that change (`allocateApIfaceName` at `0x2bea8`); the gen4m driver's soft
AP netdev is `ap0` (factory log: "Adding interface handle for ap0"). AOSP 10
always defines its own modules and their install paths, so the binary
(`/vendor/bin/hw/android.hardware.wifi@1.0-service-lazy.c17s`), its init script
and the static library are named with `.c17s`; the init script differs from the
AOSP one only in that path, and the binary is labelled `hal_wifi_default_exec`
in the device `sepolicy/file_contexts`.

Chip mode: `WIFI_HAL_INTERFACE_COMBINATIONS := {{{STA}, 1}, {{AP}, 1}, {{P2P}, 1}}`
in `BoardConfig.mk`. The factory service's feature-flags initializer builds one
mode, id 3, with that combination; the factory log reads "Configured chip in
mode 3". AP MAC randomization is left enabled, as in the factory service
(`isApMacRandomizationDisabled` returns 0).

## supplicant/: lib_driver_cmd_mt66xx

wpa_supplicant's driver-command library (`BOARD_WPA_SUPPLICANT_PRIVATE_LIB`),
written for this device, with the structure of the AOSP Broadcom library
`hardware/broadcom/wlan/bcmdhd/wpa_supplicant_8_lib/driver_cmd_nl80211.c`.
hostapd has no private library, as the factory hostapd.

The interfaces are those of the gen4m source and of the factory supplicant
(disassembly of the factory file above):

| Supplicant call | Sent as | gen4m handler |
| --- | --- | --- |
| `STOP`, `START` | interface down/up, `CTRL-EVENT-DRIVER-STATE` event | (in the supplicant) |
| `MACADDR` | interface hardware address | (in the supplicant) |
| any other driver command | `SIOCDEVPRIVATE + 1` with `struct priv_driver_cmd_s` (`char buf[512]; int used_len; int total_len;`, `gl_wext_priv.c:302`, `PRIV_CMD_SIZE` `:218`), `used_len` = command length + 1, `total_len` = 512 | `priv_support_driver_cmd`, `gl_wext_priv.c:13394`, from `gl_init.c:1077` and `gl_p2p.c:1991` |
| `set_noa` | `NL80211_CMD_TESTMODE`, `NL80211_ATTR_TESTDATA` = `{0x01000001, 28, 4, 0, count, start, duration}` | `mtk_p2p_cfg80211_testmode_p2p_sigma_cmd` index 4, `gl_p2p_cfg80211.c:3775` |
| `set_p2p_ps` | `NL80211_CMD_TESTMODE`, `NL80211_ATTR_TESTDATA` = `{0x01000001, 16, 107, ctwindow (bit 7 set unless opp_ps is 0)}` | same, index 107 |
| `get_noa`, `set_ap_wps_ie` | return 0 (no driver read-back; IEs go in the nl80211 beacon data) | |

Recorded as found:

- The factory and source-built `wlan_drv_gen4m.ko` both copy 520 bytes from
  `ifr_data` (factory module, `priv_support_driver_cmd`: `mov w2, #0x208` before
  `__arch_copy_from_user`) and copy nothing back, so driver commands return no
  reply text. `CFG_ANDROID_AOSP_PRIV_CMD`, the pointer-based layout, is not set.
  The factory supplicant's main command path (0x2183fc) uses the inline layout;
  two other call sites (0x20a404, 0x20a5f4) build the pointer layout.
- The factory supplicant set NoA with the supplicant's start time in the
  driver's interval field (0x218150 to 0x2181b4). This library does the same.
- The factory supplicant set the country code through `SIOCSIWPRIV` (0x8b0c,
  `wext_set_country`, `gl_wext.c:3829`); this library sends `COUNTRY` as a
  private command (`priv_driver_set_country`, `gl_wext_priv.c:9562`). Both end
  in `wlanoidSetCountryCode`.
- gen4m defines `RXFILTER-*`, `BTCOEXSCAN-*` and `BTCOEXMODE` but does not
  dispatch them (`gl_wext_priv.c:107-113`, command table from `:13000`); the
  driver logs them as unknown and ignores them.
- gen4m's private `P2P_SET_NOA` and `P2P_SET_PS` take a P2P role index first
  (`gl_wext_priv.c:12842`, `:12915`), which the supplicant hooks do not carry;
  hence the test mode path, as the factory supplicant used.

## Research access

Monitor mode, the driver's private commands and the other gen4m features are
reached through nl80211 and the driver itself; the HAL is not in that path.
The supplicant's `DRIVER <command>` control command passes any gen4m private
command through this library unchanged.
