#
# System properties carried from the factory build. Each value is the factory
# value, set in the factory file named on its group (vendor build.prop through
# PRODUCT_PROPERTY_OVERRIDES, vendor default.prop through
# PRODUCT_DEFAULT_PROPERTY_OVERRIDES). A property is carried when a retained
# factory file reads it or when AOSP 10 reads it and the value describes this
# hardware or its factory tuning. Every other factory property, and the reason
# it is not carried, is in docs/property_dispositions.md.
#

# Display, graphics and memory (factory vendor/default.prop, vendor/build.prop).
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=160 \
    camera.disable_zsl_mode=1 \
    ro.logd.kernel=false \
    ro.oem_unlock_supported=1

PRODUCT_PROPERTY_OVERRIDES += \
    ro.hardware.egl=mtk \
    ro.opengles.version=196610 \
    debug.sf.disable_backpressure=1 \
    dalvik.vm.heapgrowthlimit=256m \
    dalvik.vm.heapsize=512m \
    ro.lmk.downgrade_pressure=70 \
    ro.vendor.mtk_config_max_dram_size=0x800000000 \
    ro.vendor.mediatek.platform=MT6765 \
    ro.vendor.mediatek.version.branch=alps-mp-q0.mp1 \
    ro.vendor.mediatek.version.release=alps-mp-q0.mp1-V9.48 \
    ro.vendor.mtk_pq_support=2 \
    ro.vendor.mtk_pq_color_mode=1 \
    vendor.mtk.vdec.waitkeyframeforplay=9

# Platform services (factory vendor/build.prop).
PRODUCT_PROPERTY_OVERRIDES += \
    drm.service.enabled=true \
    ro.frp.pst=/dev/block/platform/bootdevice/by-name/frp \
    ro.control_privapp_permissions=enforce

# Defaults: sounds and volumes (factory vendor/build.prop). The sound files
# are installed by sounds.mk.
PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.ringtone=World.ogg \
    ro.config.notification_sound=pixiedust.ogg \
    ro.config.alarm_alert=Alarm_Classic.ogg \
    ro.config.vc_call_vol_default=5 \
    ro.config.media_vol_default=9 \
    ro.config.alarm_vol_default=9 \
    ro.com.android.mobiledata=false

# Camera (factory vendor/build.prop; read by the retained MTK camera HAL).
PRODUCT_PROPERTY_OVERRIDES += \
    vendor.camera.mdp.cz.enable=1 \
    vendor.camera.mdp.dre.enable=0 \
    ro.vendor.camera3.zsl.default=130 \
    persist.vendor.camera3.pipeline.bufnum.min.high_ram.imgo=8 \
    persist.vendor.camera3.pipeline.bufnum.min.low_ram.imgo=6 \
    persist.vendor.camera3.pipeline.bufnum.base.imgo=5 \
    persist.vendor.camera3.pipeline.bufnum.min.high_ram.rrzo=8 \
    persist.vendor.camera3.pipeline.bufnum.min.low_ram.rrzo=6 \
    persist.vendor.camera3.pipeline.bufnum.base.rrzo=5 \
    persist.vendor.camera3.pipeline.bufnum.min.high_ram.lcso=8 \
    persist.vendor.camera3.pipeline.bufnum.min.low_ram.lcso=6 \
    persist.vendor.camera3.pipeline.bufnum.base.lcso=5 \
    persist.vendor.camera3.pipeline.bufnum.min.high_ram.rsso=8 \
    persist.vendor.camera3.pipeline.bufnum.min.low_ram.rsso=6 \
    persist.vendor.camera3.pipeline.bufnum.base.rsso=5 \
    persist.vendor.camera3.pipeline.bufnum.min.high_ram.fdyuv=8 \
    persist.vendor.camera3.pipeline.bufnum.min.low_ram.fdyuv=6

# Connectivity (factory vendor/build.prop; wifi.* from factory system/build.prop,
# read by the Wi-Fi HAL service and WifiNative). GPS (read by mnld and
# mtk_agpsd). The factory wifi.tethering.interface and
# ro.vendor.wifi.sap.interface (ap0) have no reader in this build; the ap0
# name is in wifi/service.
PRODUCT_PROPERTY_OVERRIDES += \
    persist.vendor.connsys.chipid=-1 \
    persist.vendor.connsys.patch.version=-1 \
    persist.vendor.connsys.dynamic.dump=0 \
    vendor.connsys.driver.ready=no \
    wifi.interface=wlan0 \
    wifi.direct.interface=p2p0 \
    ro.vendor.mtk_log_hide_gps=1

# Modem, RIL, IMS (factory vendor/build.prop; vendor.rild.* from factory
# system/build.prop, read by the retained mtkfusionrild). vendor.rild.libargs
# ("-d /dev/ttyC0") holds a space, which PRODUCT_PROPERTY_OVERRIDES cannot
# carry; it is set in rootdir/etc/init/init.c17s.modem.rc.
PRODUCT_PROPERTY_OVERRIDES += \
    vendor.rild.libpath=mtk-ril.so \
    ro.telephony.default_network=9,9,9,9 \
    ro.telephony.sim.count=1 \
    persist.radio.multisim.config=ss \
    persist.vendor.radio.msimmode=ss \
    ro.vendor.radio.max.multisim=ss \
    ro.vendor.mtk_md1_support=10 \
    ro.vendor.mtk_ril_mode=c6m_1rild \
    ro.vendor.md_prop_ver=1 \
    ro.vendor.mtk_lte_support=1 \
    ro.vendor.mtk_c2k_lte_mode=0 \
    ro.vendor.mtk_eccci_c2k=1 \
    ro.vendor.mtk_protocol1_rat_config=Lf/Lt/W/T/G \
    ro.vendor.mtk_ps1_rat=Lf/Lt/W/T/G \
    persist.vendor.radio.mtk_ps2_rat=L/W/G \
    persist.vendor.radio.mtk_ps3_rat=G \
    ro.vendor.mtk_world_phone_policy=0 \
    ro.vendor.mtk_external_sim_only_slots=0 \
    ro.vendor.sim_me_lock_mode=0 \
    ro.vendor.mtk_flight_mode_power_off_md=1 \
    ro.vendor.mtk_data_config=1 \
    ro.vendor.mtk_embms_support=1 \
    ro.vendor.enable.geo.fencing=1 \
    ro.vendor.mtk_fd_support=1 \
    persist.vendor.radio.fd.counter=150 \
    persist.vendor.radio.fd.off.counter=50 \
    persist.vendor.radio.fd.r8.counter=150 \
    persist.vendor.radio.fd.off.r8.counter=50 \
    persist.vendor.radio.mtk_dsbp_support=1 \
    persist.vendor.ims_support=1 \
    persist.vendor.mims_support=2 \
    persist.vendor.mtk_dynamic_ims_switch=1 \
    persist.vendor.volte_support=1 \
    persist.vendor.mtk.volte.enable=1 \
    persist.vendor.mtk_ct_volte_support=1 \
    persist.vendor.vilte_support=1 \
    persist.vendor.viwifi_support=1 \
    persist.vendor.mtk_wfc_support=1
