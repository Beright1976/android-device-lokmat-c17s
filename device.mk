#
# Device configuration for the LOKMAT APPLLP 5 MAX (C17S).
#

LOCAL_PATH := device/lokmat/c17s

# The device launched on Android 10 (factory ro.product.first_api_level=29).
PRODUCT_SHIPPING_API_LEVEL := 29

# Dynamic partitions, non-A/B (factory super.bin LP metadata).
PRODUCT_USE_DYNAMIC_PARTITIONS := true

# fastbootd in recovery, used to flash logical partitions inside super.
PRODUCT_PACKAGES += \
    fastbootd \
    android.hardware.fastboot@1.0-impl-mock

# Locked clean kernel and its DT table (prebuilts/kernel/PROVENANCE.md).
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/prebuilts/kernel/Image.gz-dtb:kernel \
    $(LOCAL_PATH)/prebuilts/kernel/dtb.img:dtb.img

# Root filesystem: fstab (first stage reads it from the ramdisk), init, ueventd.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6765:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt6765 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6765:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt6765 \
    $(LOCAL_PATH)/rootdir/etc/fstab.enableswap:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.enableswap \
    $(LOCAL_PATH)/rootdir/etc/init.mt6765.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.mt6765.rc \
    $(LOCAL_PATH)/rootdir/etc/init.mt6765.usb.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.mt6765.usb.rc \
    $(LOCAL_PATH)/rootdir/etc/ueventd.mt6765.rc:$(TARGET_COPY_OUT_VENDOR)/ueventd.rc \
    $(LOCAL_PATH)/rootdir/etc/init.recovery.mt6765.rc:recovery/root/init.recovery.mt6765.rc \
    $(LOCAL_PATH)/rootdir/etc/init/init.c17s.connectivity.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.c17s.connectivity.rc \
    $(LOCAL_PATH)/rootdir/etc/init/init.c17s.modem.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.c17s.modem.rc \
    $(LOCAL_PATH)/rootdir/etc/init/init.c17s.power.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.c17s.power.rc \
    $(LOCAL_PATH)/rootdir/etc/init/init.c17s.media.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.c17s.media.rc

# HAL services built from AOSP source. Each one replaces the factory binary
# of the same name (docs/vintf_dispositions.md); the graphics, vibrator and
# audio services load retained factory modules or AOSP modules below.
PRODUCT_PACKAGES += \
    android.hardware.cas@1.1-service \
    android.hardware.configstore@1.1-service \
    android.hardware.drm@1.0-impl \
    android.hardware.drm@1.0-service \
    android.hardware.drm@1.2-service.clearkey \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.composer@2.1-impl \
    android.hardware.graphics.composer@2.1-service \
    android.hardware.graphics.mapper@2.0-impl-2.1 \
    android.hardware.health@2.0-service \
    android.hardware.keymaster@4.0-service \
    android.hardware.vibrator@1.0-impl \
    android.hardware.vibrator@1.0-service \
    android.hardware.usb@1.0-service \
    vibrator.default \
    hostapd

# HALs written for this device (gatekeeper/, light/, thermal/).
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper@1.0-service.software \
    android.hardware.light@2.0-service.c17s \
    android.hardware.thermal@1.0-service.c17s

# Userspace end of the MediaTek thermal cooler signals (thermald/).
PRODUCT_PACKAGES += \
    thermald

# Audio: effects HAL and the AOSP modules and effect libraries named by the
# retained factory audio_policy_configuration.xml and audio_effects.xml.
PRODUCT_PACKAGES += \
    android.hardware.audio.effect@5.0-impl \
    audio.a2dp.default \
    audio.bluetooth.default \
    audio.r_submix.default \
    audio.usb.default \
    libaudiopreprocessing \
    libbundlewrapper \
    libdownmix \
    libdynproc \
    libldnhncr \
    libreverbwrapper \
    libvisualizer

# Display: 480x640 panel, factory ro.sf.lcd_density=160 (mdpi).
PRODUCT_AAPT_CONFIG := normal mdpi
PRODUCT_AAPT_PREF_CONFIG := mdpi

# Factory properties and system sounds (properties.mk, sounds.mk).
$(call inherit-product, $(LOCAL_PATH)/properties.mk)
$(call inherit-product, $(LOCAL_PATH)/sounds.mk)

# Retained factory vendor files (audited extraction in vendor/lokmat/c17s).
$(call inherit-product, vendor/lokmat/c17s/c17s-vendor.mk)
