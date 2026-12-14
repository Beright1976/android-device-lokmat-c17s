# Project Black Boxx — Clean AOSP 10 Device Tree (`aosp_c17s`) (Version 1.0)

**Target Device:** LOKMAT APPLLP 5 MAX (`C17S` / `WP_C17S_PIX_TFT_D4`)  
**Silicon:** MediaTek MT6762V/WB (ARM64 Cortex-A53 octa-core, MT6765 BSP)  
**OS Baseline:** Clean AOSP 10 (API 29 / VNDK 29)  
**Branch:** `c17s-aosp10`  
**Release:** **Version 1.0** — First complete, independently built, hardware-booting AOSP 10 device tree for the LOKMAT APPLLP 5 MAX.

---

> [!CAUTION]
> **IMMUTABLE THERMAL, POWER & PARTITION SAFETY POLICY (LOKMAT APPLLP 5 MAX / C17S)**
>
> This device is a compact wrist-worn wearable containing phone-class silicon. Its thermal policies (`thermal/`, `thermald/`), power/charging constraints, and GPT/dynamic-partition geometry (`BoardConfig.mk`) enforce physical hardware safety limits.
>
> **No commits or pull requests modifying thermal policies, trip points, mitigation thresholds, battery/charger behavior, or partition geometry will be accepted without complete, reproducible physical bench-test evidence.** See [CONTRIBUTING.md](CONTRIBUTING.md).

---

## Overview

This repository is the clean AOSP 10 device tree (`device/lokmat/c17s`) for **Project Black Boxx**. Rather than repackaging or debloating the factory white-label ODM ROM, every replaceable userspace HAL, service definition, init script, property, VINTF manifest, and SELinux policy is constructed cleanly from AOSP 10 source and grounded in the [LOKMAT 5 MAX Full Device Digital Twin](https://github.com/Beright1976/mt6762-mt6765-Lokmat5Max-FullDeviceDatabase).

### Companion Project Black Boxx Repositories

- **Clean Kernel (Version 1.0):** [`android-kernel-lokmat-mt6765`](https://github.com/Beright1976/android-kernel-lokmat-mt6765) (`c17s-aosp10`)
- **Clean Little Kernel Bootloader (Version 1.0):** [`android-bootable-bootloader-lk-lokmat-c17s`](https://github.com/Beright1976/android-bootable-bootloader-lk-lokmat-c17s) (`c17s-aosp10`)
- **Full Device Digital Twin & SBOM:** [`mt6762-mt6765-Lokmat5Max-FullDeviceDatabase`](https://github.com/Beright1976/mt6762-mt6765-Lokmat5Max-FullDeviceDatabase)

---

## Clean Source-Built Architecture

| Component | Implementation in `device/lokmat/c17s` |
| --- | --- |
| **Product & Board** | `aosp_c17s` (`AndroidProducts.mk`, `aosp_c17s.mk`, `BoardConfig.mk`, `device.mk`), dynamic `super.img` (`4 GiB`, `system` + `vendor` + `product`), AVB 2.0 chained descriptors |
| **Security & Crypto** | Clean AOSP software Keymaster (`android.hardware.keymaster@4.0-service`) + source-built software Gatekeeper (`gatekeeper/`) — honest software-backed security properties, zero ODM bypasses |
| **Thermal Management** | Clean source-built `thermal/` HAL + clean `thermald/` preserving verified C17S thermal policies |
| **Display & Backlight** | `480×640` `mdpi` (`160 dpi`), source-built `light/` HAL controlling MT6370 `/sys/class/leds/lcd-backlight` |
| **Wi-Fi Stack** | Source-built AOSP `wpa_supplicant` + `lib_driver_cmd_mt66xx` (with CFI sanitization) + source-built Wi-Fi HAL (`wifi/`) replacing factory ODM Wi-Fi binaries |
| **Media & Audio** | Open-source AOSP software OMX codecs (`android.hardware.media.omx@1.0-service`), hardware-exact `configs/media/media_profiles_V1_0.xml`, XML audio policy (`USE_XML_AUDIO_POLICY_CONF := 1`) |
| **Init & Rootdir** | Clean `rootdir/etc/init.mt6765.rc` and `fstab.mt6765` (with `hwservicemanager.ready` synchronization prior to `mount_all`) |
| **SELinux Policy** | Clean AOSP SELinux policy with audited board-specific rules (`sepolicy/`), zero inherited Wiite allowlists |
| **Kernel Prebuilts** | Verified Version 1.0 `Image.gz-dtb`, `dtb.img`, `dtbo.img`, and signed connectivity `.ko` modules with SHA-256 provenance (`prebuilts/kernel/SHA256SUMS`) |

---

## Repository Layout

```text
AndroidProducts.mk              # Product lunch registration (aosp_c17s)
aosp_c17s.mk                    # Top-level AOSP 10 product definition
BoardConfig.mk                  # Partition geometry, AVB 2.0, VNDK 29, Treble & display flags
device.mk                       # HAL packages, media configs, properties & rootdir installation
properties.mk                   # Audited system/vendor properties (see docs/property_dispositions.md)
sounds.mk                       # System audio assets
bluetooth/                      # Board Bluetooth configuration
configs/media/                  # Open-source OMX codec config & hardware media profiles
gatekeeper/                     # Source-built Gatekeeper HAL
light/                          # Source-built Light HAL (MT6370 backlight)
thermal/                        # Source-built Thermal HAL
thermald/                       # Clean thermal daemon preserving C17S safety limits
wifi/                           # Source-built Wi-Fi HAL & wpa_supplicant gen4m driver-command lib
rootdir/                        # Clean init.mt6765.rc, ueventd & fstab
sepolicy/                       # Clean AOSP board SELinux policy
vintf/                          # Audited VINTF device manifest & compatibility matrix
prebuilts/kernel/               # Version 1.0 kernel Image.gz-dtb, dtb/dtbo, signed .ko + SHA256SUMS
tools/factory_sepolicy.py       # Policy audit helper
docs/                           # Complete disposition records (config, properties, rootdir, VINTF, recovery)
```

---

## Building AOSP 10 for `aosp_c17s`

Place this repository at `device/lokmat/c17s` (and the companion vendor tree at `vendor/lokmat/c17s`) inside your clean AOSP 10 source tree:

```bash
source build/envsetup.sh
lunch aosp_c17s-userdebug
m -j"$(nproc)"
```

Verify the bundled kernel prebuilts before building:

```bash
(cd device/lokmat/c17s/prebuilts/kernel && sha256sum -c SHA256SUMS)
```

---

## Documentation Index

Every retention, replacement, and removal decision is documented in `docs/`:

- **[Config Dispositions](docs/config_dispositions.md)** — Board configuration and feature flag accounting.
- **[Property Dispositions](docs/property_dispositions.md)** — Line-by-line accounting of retained vs. removed system/vendor properties.
- **[Rootdir Dispositions](docs/rootdir_dispositions.md)** — Init services, triggers, and fstab accounting.
- **[VINTF Dispositions](docs/vintf_dispositions.md)** — Hardware interface manifest and compatibility matrix accounting.
- **[Recovery Handling](docs/recovery.md)** — Recovery partition, `para` BCB behavior, and flashing notes.
- **[Kernel Prebuilt Provenance](prebuilts/kernel/PROVENANCE.md)** — Exact source commits, signing key SPKI, and SHA-256 verification.
- **[Contributing Policy](CONTRIBUTING.md)** — Safety gates and contribution standards.

---

## License

This AOSP device tree is licensed under the **Apache License 2.0** (see [LICENSE](LICENSE)). The bundled `prebuilts/kernel/` binaries are compiled from [`android-kernel-lokmat-mt6765`](https://github.com/Beright1976/android-kernel-lokmat-mt6765) (`GPL-2.0`).
