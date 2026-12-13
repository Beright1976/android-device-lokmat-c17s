# Root filesystem: factory items not carried

The clean root filesystem files are rebuilt from the factory files listed in
each file's header. This page lists every factory item left out, with the
reason. Everything not listed here was carried with the factory values.

## fstab (factory /vendor/etc/fstab.mt6765)

| Factory item | Reason |
| :--- | :--- |
| `avb_keys=/avb/q-gsi.avbpubkey:/avb/r-gsi.avbpubkey:/avb/s-gsi.avbpubkey` on system | GSI keys; the chain is verified with the project keys only |
| `/metadata` on `md_udc` | Moved to the GPT `metadata` partition (approved). `md_udc` is left untouched |
| `fileencryption=aes-256-xts` | Written as `aes-256-xts:aes-256-cts` (factory set the filenames mode by `ro.crypto.volume.filenames_mode=aes-256-cts`) |
| `md1dsp`, `md1arm7`, `md3img`, `odmdtbo` entries | Not in the GPT |

## ueventd (factory /vendor/ueventd.rc)

| Factory entries | Reason |
| :--- | :--- |
| `mmcblk0boot0`, `mmcblk0boot1` | Preloader boot areas; group write was for the factory OTA updater, which is not carried |
| `misc-sd`, `misc2`, `secro`, `md1img_a`, `md1img_b`, `md1dsp` | No such partition or node on this device |
| `/dev/fm` | No FM radio driver is built (factory loaded `fmradio_drv.ko`, which has no clean build) |
| NFC (`msr3110`, `mt6605`, `st21nfc`) | No NFC hardware |
| Trusty, Trustonic, TrustKernel nodes | Software Keymaster and Gatekeeper; no TEE client is carried |
| `ttyUSB*`, `ttySDIO*`, `ttyRB*`, `ttyACM0`, `eemcs*`, `emd*`, `ccci2_aud`, `ccci3_*`, `eemcs_aud`, `md2_postfix` | External modem, VIA modem and second/third modem paths; this device has modem 1 only |
| `/dev/log/ksystem` | Legacy logger node |
| `irtx`, `ir-learning` | No IR hardware |
| `leds-mt65xx` red, green, blue | No such LEDs (factory `/sys/class/leds` has `lcd-backlight`, `mt6370_pmu_bled`, `vibrator`) |
| `mtgpio` | Engineering GPIO access |
| `mali` | GPU is PowerVR, not Mali |
| `touch`, `hotknot` | MTK touch engineering nodes; touch input uses the input subsystem |
| `RT_Monitor`, `kick_powerkey` | MTK hang detector client, not carried (AEE excluded) |

## init.mt6765.rc (factory /vendor/etc/init/hw/init.mt6765.rc)

| Factory item | Reason |
| :--- | :--- |
| Imports `init.project.rc`, `FWUpgradeInit.rc`, `init.aee.rc` (vendor and system), `init.volte.rc`, `init.mal.rc`, `init.sensor_1_0.rc`, `init.ago.rc`, `init.modem.rc` | Replaced by this file and `init.c17s.*.rc`; AEE and the sensor HAL are excluded |
| `mount debugfs` in early-init | Not needed by any carried component |
| `/custom`, `/mnt/cd-rom`, `iAmCdRom.iso` loop mount | Factory customer and CD-ROM image paths, not carried |
| `/proc/lk_env` ownership | No carried user |
| `bg_non_interactive` rt_runtime | No such cgroup in AOSP 10 (`system/core/rootdir`, `libprocessgroup` profiles) |
| Charger: `start servicemanager`, `hwservicemanager`, `light-hal-2-0`, `health-hal-2-0`, `chmod 0666 /dev/kmsg` | AOSP charger mode starts its own services; world-writable kmsg is not carried |
| Charger: red and green LED ownership | No such LEDs |
| `wait_for_prop hwservicemanager.ready`, `start vendor.boot-hal-1-0` | Boot control HAL is for A/B devices; this device is non-A/B |
| `/proc/freqhopping/*`, `/proc/cpu_ss/*`, `/sys/bus/platform/drivers/eint/current_eint`, `baseband_regdump`, `pmic_access*`, `mt6311_access` | Engineering mode tools, not carried |
| Preloader A/B symlinks | Factory OTA updater only |
| `/proc/mtprof/*` ownership | No carried user |
| `/sys/class/misc/scp/*`, `/sys/class/misc/sspm/*` log nodes | Factory mobile log daemon, not carried |
| `/etc/radvd/radvd.conf` chmod | AOSP 10 ships no such file |
| Mali, `pmem_multimedia`, `goodix_fp`, `MJC`, `TV-out`, `hdmitx`, `MATV`, `uibc`, `ancservice`, `vow`, `mt_otg_test`, `mtk_almk`, `mtk_sched`, `ebc`, `uio0`, `exm0`, `/proc/secmem0` | Hardware or software not present on this device or not carried |
| `/dev/alarm` | The Android alarm-dev driver is not in the clean kernel |
| `audio_scp`, `rt5509_param`, `mt6660-param` | Smart amplifier paths. The kernel config builds the RT5509 driver, but no RT5509 or MT6660 device is bound in the factory kernel surface inventory |
| `FM50AF`, `MAIN2AF`, `SUBAF` and other unused AF nodes | Only `DW9714AF` (and `MAINAF`) belong to this device's cameras |
| Touch `tpd_*` parameters, `msensor`/`gsensor` and `input1`..`input10` sensor controls | Engineering and sensor HAL paths; the sensor HAL is excluded |
| `/sys/class/android_usb/android0/iSerial` | Legacy gadget driver; the kernel uses configfs |
| Netlog `/proc/net/*` ownership changes | Factory netlog tool, not carried |
| `wiite_corp_ctrl` nodes, `ttyS1` world access | Wiite companion stack, excluded |
| `ttyGS0`, `ttyGS1`, `ttyGS3` (ATCI, EMCSMDLOGGER) | Engineering serial gadgets, not carried |
| `on property:ro.board.platform=mt6753` | Different SoC |
| `vold.decrypt` bootprof markers | No effect on this build |
| `net.tcp.buffersize.*` setprops | In the factory file these sit inside the `vold.decrypt=trigger_shutdown_framework` trigger, so they only ran at framework shutdown. Not carried |
| `persist.sys.strictmode.disable` | Same placement as above |
| `bugreport` keycode service | AOSP provides bugreport |
| `pppoe_wlan0`, `cmmb`, `meta_tst`, `loghidlsysservice`, `osi` services | Not carried (engineering, meta mode and absent features) |
| `/sys/power/tuxonice`, `/sys/power/sb_state` | Not created by the clean kernel (no such code in `kernel/power`) |
| Button, keyboard and jogball backlight triggers | No such LEDs |
| `/proc/ppm/dump_cluster_2_dvfs_table` | MT6765 has two CPU clusters |
| fpsgo debugfs nodes, `insmod fpsgo.ko` | The clean kernel builds FPSGO in (`CONFIG_MTK_FPSGO_V3=y`); there is no module to load and debugfs is not mounted |
| `/proc/mtprintk` writes | No carried user |

## Service rc files

| Factory item | Reason |
| :--- | :--- |
| `ccci3_mdinit`, `vendor.ccci3_fsd`, md3 directories | Modem 3 does not exist (no `md3img` in the GPT; not running in the factory capture) |
| `start wlan_assistant` (factory init.wlan_drv.rc) | `wlan_assistant` is excluded |
| `stp_dump` service and its triggers | Not carried |
| `lbs_dbg` | Debug process, not carried |
| `volte_md_status` path `/system/vendor/bin/volte_md_status` | Written as `/vendor/bin/volte_md_status`, the same file |
| init.modem.rc: `md_minilog_util`, `viarild`, `permission_check`, `pppd_gprs`, `pppd` | Not carried |
| init.project.rc: `fuse_usbotg`, `spm_script`, `remosaic_daemon`, `/proc/smb/ScreenComm`, `/dev/spm` | Not carried (sdcardfs and AOSP storage handle OTG) |

## USB (factory /vendor/etc/init/hw/init.mt6765.usb.rc)

| Factory item | Reason |
| :--- | :--- |
| ACM configurations (`vendor.usb.acm_*`) and their PIDs | Modem logging serial ports, not carried |
| Mass storage, HID (charger), VIA modem functions | Engineering and modem paths, not carried |
| `/sys/class/usb_rawbulk/*`, `ttyGS0`..`ttyGS3` ownership | VIA modem and engineering serial gadgets |
| `/sys/devices/platform/mt_usb/saving` writes | Used only by the ACM configurations |
| `f_mtp/cpu_mask` on `android_usb` | Legacy gadget driver path |

## Recovery (factory recovery ramdisk init.recovery.mt6765.rc)

| Factory item | Reason |
| :--- | :--- |
| Preloader A/B symlinks | Factory OTA updater only |
