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

# Display: 480x640 panel, factory ro.sf.lcd_density=160 (mdpi).
PRODUCT_AAPT_CONFIG := normal mdpi
PRODUCT_AAPT_PREF_CONFIG := mdpi

# Retained factory vendor files (audited extraction in vendor/lokmat/c17s).
$(call inherit-product, vendor/lokmat/c17s/c17s-vendor.mk)
