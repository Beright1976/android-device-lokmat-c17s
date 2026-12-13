#
# Clean AOSP 10 product for the LOKMAT APPLLP 5 MAX (C17S).
#
# Identity is what the device is. The factory build properties used fake
# values (brand and manufacturer "SPRD") and a spoofed GMS fingerprint; none
# of those are carried. The model string "LOKMAT APPLLP 5 MAX" is the factory
# model (factory ro.product.*.model). The board name WP_C17S_PIX_TFT_D4 is set
# in BoardConfig.mk (factory ro.product.board).
#

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/mainline.mk)
$(call inherit-product, device/lokmat/c17s/device.mk)

PRODUCT_NAME := aosp_c17s
PRODUCT_DEVICE := c17s
PRODUCT_BRAND := LOKMAT
PRODUCT_MANUFACTURER := LOKMAT
PRODUCT_MODEL := LOKMAT APPLLP 5 MAX
