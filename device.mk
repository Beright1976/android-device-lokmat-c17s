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
    android.hardware.media.omx@1.0-service \
    android.hardware.vibrator@1.0-impl \
    android.hardware.vibrator@1.0-service \
    android.hardware.usb@1.0-service \
    vibrator.default

# HALs written for this device (gatekeeper/, light/, thermal/).
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper@1.0-service.software \
    android.hardware.light@2.0-service.c17s \
    android.hardware.thermal@1.0-service.c17s

# Wi-Fi HAL service built from the AOSP source (wifi/service); AOSP
# wpa_supplicant (with wifi/supplicant) and hostapd.
PRODUCT_PACKAGES += \
    android.hardware.wifi@1.0-service-lazy.c17s \
    hostapd \
    wpa_supplicant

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

# Open-source AOSP software OMX media codecs and hardware-exact media profiles.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/media/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    $(LOCAL_PATH)/configs/media/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_video.xml

# Display: 480x640 panel, factory ro.sf.lcd_density=160 (mdpi).
PRODUCT_AAPT_CONFIG := normal mdpi
PRODUCT_AAPT_PREF_CONFIG := mdpi

# Resource overlays (navigation bar, full gesture navigation, pill-free gestural mode).
DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

# Platform features: the factory /vendor/etc/permissions set, from AOSP 10
# frameworks/native/data/etc (docs/config_dispositions.md).
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.audio.low_latency.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.audio.low_latency.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.camera.full.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.full.xml \
    frameworks/native/data/etc/android.hardware.camera.raw.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.raw.xml \
    frameworks/native/data/etc/android.hardware.faketouch.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.faketouch.xml \
    frameworks/native/data/etc/android.hardware.location.gps.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.location.gps.xml \
    frameworks/native/data/etc/android.hardware.opengles.aep.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.opengles.aep.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.telephony.ims.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.ims.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.distinct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.distinct.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.host.xml \
    frameworks/native/data/etc/android.hardware.vulkan.compute-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.compute-0.xml \
    frameworks/native/data/etc/android.hardware.vulkan.level-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.level-0.xml \
    frameworks/native/data/etc/android.hardware.vulkan.version-1_1.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.version-1_1.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.wifi.passpoint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.passpoint.xml \
    frameworks/native/data/etc/android.software.ipsec_tunnels.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.ipsec_tunnels.xml \
    frameworks/native/data/etc/android.software.midi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.midi.xml \
    frameworks/native/data/etc/android.software.verified_boot.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.verified_boot.xml \
    frameworks/native/data/etc/handheld_core_hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/handheld_core_hardware.xml \
    $(LOCAL_PATH)/configs/permissions/c17s_unavailable_features.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/c17s_unavailable_features.xml

# Factory properties and system sounds (properties.mk, sounds.mk).
$(call inherit-product, $(LOCAL_PATH)/properties.mk)
$(call inherit-product, $(LOCAL_PATH)/sounds.mk)

# Retained factory vendor files (audited extraction in vendor/lokmat/c17s).
$(call inherit-product, vendor/lokmat/c17s/c17s-vendor.mk)
