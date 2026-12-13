#
# Board configuration for the LOKMAT APPLLP 5 MAX (C17S).
# MediaTek MT6762V/WB on the MT6765 BSP. Clean AOSP 10.
#
# Every value below is taken from the factory images, the factory GPT,
# the factory build properties, or the locked clean kernel and LK.
# The source of each value is named next to it.
#

DEVICE_PATH := device/lokmat/c17s

# ---------------------------------------------------------------------------
# Project keys.
# Private keys stay in the project's local_keys directory (0700/0600) and are
# never committed. The build reads them from the path in BLACK_BOXX_LOCAL_KEYS.
# ---------------------------------------------------------------------------
ifeq ($(strip $(BLACK_BOXX_LOCAL_KEYS)),)
  $(error BLACK_BOXX_LOCAL_KEYS is not set. Export it as the absolute path of the project local_keys directory)
endif
C17S_KEYS := $(patsubst %/,%,$(BLACK_BOXX_LOCAL_KEYS))
C17S_AVB_KEYS := c17s_avb_vbmeta c17s_avb_boot c17s_avb_recovery c17s_avb_vbmeta_system c17s_avb_vbmeta_vendor
$(foreach k,$(C17S_AVB_KEYS),$(if $(wildcard $(C17S_KEYS)/$(k).pem),,$(error Missing AVB key $(C17S_KEYS)/$(k).pem)))

# ---------------------------------------------------------------------------
# Architecture.
# Factory /vendor/default.prop: ro.bionic.arch=arm64, ro.bionic.cpu_variant=cortex-a53,
# ro.bionic.2nd_arch=arm, ro.bionic.2nd_cpu_variant=cortex-a53, ro.zygote=zygote64_32.
# Factory /system/build.prop: ro.product.cpu.abilist=arm64-v8a,armeabi-v7a,armeabi.
# ---------------------------------------------------------------------------
TARGET_ARCH := arm64
TARGET_ARCH_VARIANT := armv8-a
TARGET_CPU_ABI := arm64-v8a
TARGET_CPU_ABI2 :=
TARGET_CPU_VARIANT := cortex-a53

TARGET_2ND_ARCH := arm
TARGET_2ND_ARCH_VARIANT := armv8-a
TARGET_2ND_CPU_ABI := armeabi-v7a
TARGET_2ND_CPU_ABI2 := armeabi
TARGET_2ND_CPU_VARIANT := cortex-a53

TARGET_USES_64_BIT_BINDER := true

# ---------------------------------------------------------------------------
# Platform.
# Factory /vendor/build.prop: ro.board.platform=mt6765, ro.product.board=WP_C17S_PIX_TFT_D4.
# ---------------------------------------------------------------------------
TARGET_BOARD_PLATFORM := mt6765
TARGET_BOOTLOADER_BOARD_NAME := WP_C17S_PIX_TFT_D4
TARGET_NO_BOOTLOADER := true
TARGET_NO_RADIOIMAGE := true

# ---------------------------------------------------------------------------
# Kernel and boot image.
# Header values match factory boot.bin and recovery.bin (header v2, page 2048,
# kernel 0x40080000, ramdisk 0x51b00000, second 0x40f00000, tags 0x47880000,
# dtb 0x47880000). The kernel, dtb table and dtbo table are the locked clean
# kernel artifacts in prebuilts/kernel (see prebuilts/kernel/PROVENANCE.md).
# The factory command line is "bootopt=64S3,32N2,64N2 buildvariant=user";
# the build appends buildvariant itself.
# ---------------------------------------------------------------------------
BOARD_KERNEL_BASE := 0x40000000
BOARD_KERNEL_PAGESIZE := 2048
BOARD_KERNEL_OFFSET := 0x00080000
BOARD_RAMDISK_OFFSET := 0x11b00000
BOARD_SECOND_OFFSET := 0x00f00000
BOARD_KERNEL_TAGS_OFFSET := 0x07880000
BOARD_DTB_OFFSET := 0x07880000
BOARD_BOOT_HEADER_VERSION := 2

BOARD_KERNEL_CMDLINE := bootopt=64S3,32N2,64N2
# SELinux runs permissive for bring-up only; this line is removed when the
# policy is switched to enforcing.
BOARD_KERNEL_CMDLINE += androidboot.selinux=permissive
BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/vendor

BOARD_MKBOOTIMG_ARGS := \
    --kernel_offset $(BOARD_KERNEL_OFFSET) \
    --ramdisk_offset $(BOARD_RAMDISK_OFFSET) \
    --second_offset $(BOARD_SECOND_OFFSET) \
    --tags_offset $(BOARD_KERNEL_TAGS_OFFSET) \
    --dtb_offset $(BOARD_DTB_OFFSET) \
    --header_version $(BOARD_BOOT_HEADER_VERSION)

# Factory boot.bin carries the dtb in the header v2 dtb section as a DT table;
# the clean dtb.img is the same format.
BOARD_INCLUDE_DTB_IN_BOOTIMG := true

# Factory recovery.bin carries a recovery dtbo (header v2).
BOARD_PREBUILT_DTBOIMAGE := $(DEVICE_PATH)/prebuilts/kernel/dtbo.img
BOARD_INCLUDE_RECOVERY_DTBO := true

# Kernel modules. Factory loads these five from /vendor/lib/modules
# (factory init rc: insmod /vendor/lib/modules/<name>.ko).
BOARD_VENDOR_KERNEL_MODULES := \
    $(DEVICE_PATH)/prebuilts/kernel/modules/wmt_drv.ko \
    $(DEVICE_PATH)/prebuilts/kernel/modules/wmt_chrdev_wifi.ko \
    $(DEVICE_PATH)/prebuilts/kernel/modules/wlan_drv_gen4m.ko \
    $(DEVICE_PATH)/prebuilts/kernel/modules/bt_drv.ko \
    $(DEVICE_PATH)/prebuilts/kernel/modules/gps_drv.ko

# ---------------------------------------------------------------------------
# Partitions (factory GPT, 512-byte sectors).
# ---------------------------------------------------------------------------
BOARD_BOOTIMAGE_PARTITION_SIZE := 33554432
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 33554432
BOARD_DTBOIMG_PARTITION_SIZE := 8388608
BOARD_CACHEIMAGE_PARTITION_SIZE := 452984832
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_USERDATAIMAGE_PARTITION_SIZE := 119706467840
BOARD_USERDATAIMAGE_FILE_SYSTEM_TYPE := ext4

BOARD_SYSTEMIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_VENDORIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_PRODUCTIMAGE_FILE_SYSTEM_TYPE := ext4
TARGET_COPY_OUT_VENDOR := vendor
TARGET_COPY_OUT_PRODUCT := product

TARGET_USERIMAGES_USE_EXT4 := true
BOARD_USES_METADATA_PARTITION := true

# Dynamic partitions (factory super.bin LP metadata: version 10.0,
# metadata_slot_count 2, groups "default" and "main", main maximum
# 4292870144 B holding system, vendor and product). Non-A/B.
BOARD_SUPER_PARTITION_SIZE := 4294967296
BOARD_SUPER_PARTITION_GROUPS := main
BOARD_MAIN_SIZE := 4292870144
BOARD_MAIN_PARTITION_LIST := system vendor product

# ---------------------------------------------------------------------------
# Recovery.
# ---------------------------------------------------------------------------
TARGET_RECOVERY_FSTAB := $(DEVICE_PATH)/rootdir/etc/fstab.mt6765

# ---------------------------------------------------------------------------
# Android Verified Boot 2.0.
# Chain layout mirrors factory vbmeta.bin: recovery at location 1,
# vbmeta_system at 2, boot at 3, vbmeta_vendor at 4, dtbo as a hash
# descriptor in vbmeta. All factory images use SHA256_RSA2048, rollback
# index 0 and flags 0. The vbmeta key is the key compiled into the clean LK.
# ---------------------------------------------------------------------------
BOARD_AVB_ENABLE := true
BOARD_AVB_ALGORITHM := SHA256_RSA2048
BOARD_AVB_KEY_PATH := $(C17S_KEYS)/c17s_avb_vbmeta.pem
BOARD_AVB_ROLLBACK_INDEX := 0

BOARD_AVB_RECOVERY_KEY_PATH := $(C17S_KEYS)/c17s_avb_recovery.pem
BOARD_AVB_RECOVERY_ALGORITHM := SHA256_RSA2048
BOARD_AVB_RECOVERY_ROLLBACK_INDEX := 0
BOARD_AVB_RECOVERY_ROLLBACK_INDEX_LOCATION := 1

BOARD_AVB_VBMETA_SYSTEM := system product
BOARD_AVB_VBMETA_SYSTEM_KEY_PATH := $(C17S_KEYS)/c17s_avb_vbmeta_system.pem
BOARD_AVB_VBMETA_SYSTEM_ALGORITHM := SHA256_RSA2048
BOARD_AVB_VBMETA_SYSTEM_ROLLBACK_INDEX := 0
BOARD_AVB_VBMETA_SYSTEM_ROLLBACK_INDEX_LOCATION := 2

BOARD_AVB_BOOT_KEY_PATH := $(C17S_KEYS)/c17s_avb_boot.pem
BOARD_AVB_BOOT_ALGORITHM := SHA256_RSA2048
BOARD_AVB_BOOT_ROLLBACK_INDEX := 0
BOARD_AVB_BOOT_ROLLBACK_INDEX_LOCATION := 3

BOARD_AVB_VBMETA_VENDOR := vendor
BOARD_AVB_VBMETA_VENDOR_KEY_PATH := $(C17S_KEYS)/c17s_avb_vbmeta_vendor.pem
BOARD_AVB_VBMETA_VENDOR_ALGORITHM := SHA256_RSA2048
BOARD_AVB_VBMETA_VENDOR_ROLLBACK_INDEX := 0
BOARD_AVB_VBMETA_VENDOR_ROLLBACK_INDEX_LOCATION := 4

# ---------------------------------------------------------------------------
# Treble.
# ---------------------------------------------------------------------------
BOARD_VNDK_VERSION := current
DEVICE_MANIFEST_FILE := $(DEVICE_PATH)/vintf/manifest.xml
DEVICE_MATRIX_FILE := $(DEVICE_PATH)/vintf/compatibility_matrix.xml

# ---------------------------------------------------------------------------
# Display: SurfaceFlinger configstore values of the factory
# /vendor/bin/hw/android.hardware.configstore@1.1-service (sha256
# fbe1c2ebe48cfb36250cf4ac0a911384a54dd75308c00839d77d7f383026b46a), read from its ISurfaceFlingerConfigs
# vtable (0x40b0-0x4110) and getters. Specified values: vsync offsets
# 8300000 ns (0x31f8, both slots), present-time offset 0 (0x3458),
# HWC for RGB-to-YUV true (0x33e0), framebuffer acquired buffers 3 (0x32e8).
# Every other getter returns the AOSP default (wide color false, HDR false,
# sync framework true, allocator service false, context priority, VR
# flinger, virtual display size and display orientation unspecified).
# ---------------------------------------------------------------------------
VSYNC_EVENT_PHASE_OFFSET_NS := 8300000
SF_VSYNC_EVENT_PHASE_OFFSET_NS := 8300000
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true
NUM_FRAMEBUFFER_SURFACE_BUFFERS := 3

# ---------------------------------------------------------------------------
# Connectivity.
# ---------------------------------------------------------------------------
# Default Bluetooth adapter name (bluetooth/bdroid_buildcfg.h).
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := $(DEVICE_PATH)/bluetooth

# AOSP hostapd over nl80211 with no driver private library, as the factory
# /vendor/bin/hw/hostapd (DT_NEEDED has no private library; "driver=nl80211").
BOARD_HOSTAPD_DRIVER := NL80211

# Wi-Fi HAL: AOSP libwifi-hal with the device's vendor part (wifi/hal) and the
# AOSP 1.3 service (wifi/service). Driver control as in the factory
# libwifi-hal.so: the gen4m wmt_chrdev_wifi node takes "1"/"0" and, for
# firmware paths, "STA"/"AP"/"P2P".
BOARD_WLAN_DEVICE := MediaTek
WIFI_DRIVER_STATE_CTRL_PARAM := /dev/wmtWifi
WIFI_DRIVER_STATE_ON := 1
WIFI_DRIVER_STATE_OFF := 0
WIFI_DRIVER_FW_PATH_PARAM := /dev/wmtWifi
WIFI_DRIVER_FW_PATH_STA := STA
WIFI_DRIVER_FW_PATH_AP := AP
WIFI_DRIVER_FW_PATH_P2P := P2P
# One chip mode (id 3) with one STA, one AP and one P2P interface, as the
# factory service (its feature-flags initializer; "Configured chip in mode 3"
# in the factory log).
WIFI_HAL_INTERFACE_COMBINATIONS := {{{STA}, 1}, {{AP}, 1}, {{P2P}, 1}}
