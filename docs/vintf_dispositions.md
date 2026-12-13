# VINTF: factory HALs and how this build serves them

Source: factory /vendor/etc/vintf/manifest.xml (assembled, target level 4,
sepolicy 29.0), the factory gpu fragment, factory
/vendor/etc/vintf/compatibility_matrix.xml, and the factory live capture
(services/hidl_services.txt, processes/ps.txt).

## Served by retained factory binaries (declared in vintf/manifest.xml)

| HAL | Factory server |
| :--- | :--- |
| audio 5.0, audio.effect 5.0, bluetooth.audio 2.0 | android.hardware.audio@5.0-service-mediatek |
| bluetooth 1.0 | android.hardware.bluetooth@1.0-service-mediatek |
| camera.provider 2.4 internal/0, mediatek camera.bgservice 1.1 | camerahalserver |
| gnss 1.1, 2.0 | android.hardware.gnss@2.0-service-mediatek |
| power 1.3, mediatek power 2.1, mediatek mtkpower 1.0 | vendor.mediatek.hardware.mtkpower@1.0-service |
| radio 1.4 (slot1, imsAospSlot1, se1, em1), ISap 1.2 slot1, radio.config 1.1, mediatek mtkradioex 1.5, mediatek radio_op 2.0 | mtkfusionrild |
| wifi 1.3 | android.hardware.wifi@1.0-service-lazy-mediatek |
| wifi.supplicant 1.2, mediatek wifi.supplicant 2.0 | wpa_supplicant (factory build) |
| mediatek lbs 1.0 | lbs_hidl_service |
| mediatek mms 1.3, pq 2.3, gpu 1.0, nvram 1.1, netdagent 1.0, videotelephony 1.0 | the factory service of the same name |

## Served by AOSP services built from source

| HAL | AOSP module | Factory |
| :--- | :--- | :--- |
| configstore 1.1 | android.hardware.configstore@1.1-service | Binary of the same name |
| drm 1.0 default, drm 1.2 clearkey | android.hardware.drm@1.0-service, android.hardware.drm@1.2-service.clearkey | Binaries of the same name |
| graphics allocator 2.0, composer 2.1, mapper 2.1 | AOSP services and impls, loading retained gralloc.mt6765 and hwcomposer.mt6765 | Binaries of the same name, same modules |
| health 2.0 | android.hardware.health@2.0-service | Binary of the same name |
| keymaster 4.0 | android.hardware.keymaster@4.0-service (software, SecurityLevel::SOFTWARE) | Binary of the same name |
| vibrator 1.0 | android.hardware.vibrator@1.0-service with vibrator.default (drives /sys/class/leds/vibrator) | Binaries of the same name |
| wifi.hostapd 1.1 | hostapd (external/wpa_supplicant_8) | Binary of the same name |
| cas 1.1 | android.hardware.cas@1.1-service (installs its own manifest fragment) | Binary and fragment of the same name |

## Served by clean implementations in this tree (each declares its own fragment)

| HAL | Factory |
| :--- | :--- |
| gatekeeper 1.0 | android.hardware.gatekeeper@1.0-service over the closed MTK gatekeeper.default / libSoftGatekeeper.so |
| light 2.0 | android.hardware.light@2.0-service-mediatek (excluded in the vendor tree) |
| thermal | android.hardware.thermal@1.0-service over the closed thermal.mt6765 module (excluded in the vendor tree) |
| usb 1.1 | android.hardware.usb@1.1-service-mediatek (excluded in the vendor tree) |

## Not carried

| HAL | Reason |
| :--- | :--- |
| drm 1.2 widevine | Proprietary DRM, excluded in the vendor tree |
| media.omx 1.0 | MTK hardware codecs (libMtkOmx*, mtkcodecservice) are excluded in the vendor tree; media uses the AOSP software codecs in the media.swcodec APEX (Codec 2.0). Optional in compatibility matrix 4 |
| memtrack 1.0 | The only implementation was the closed memtrack.mt6765 module, excluded in the vendor tree. Optional in compatibility matrix 4. Effect: no per-process graphics memory figures in dumpsys meminfo |
| secure_element 1.0 SIM1 | No secure element is recorded in the hardware Twin; the factory ODM manifest also declared OMAPI disabled |
| sensors 2.0 | Factory sensor data came through the Wiite kernel stack, which is not in the clean kernel (vendor tree exclusions) |
| mediatek atci 1.0, engineermode 1.2 | Factory test and debug interfaces |
| mediatek mtkcodecservice 1.1 | MTK hardware codecs, excluded |

The `override="true"` attributes on the factory radio, mtkradioex and
secure_element entries came from the factory ODM SKU manifests
(manifest_ss*.xml); this build has one device manifest, so they are not
needed.

## Compatibility matrix

vintf/compatibility_matrix.xml has the same requirements as the factory
device matrix: android.frameworks.schedulerservice 1.0,
android.frameworks.sensorservice 1.0, android.hidl.allocator 1.0,
android.hidl.manager 1.0, android.hidl.memory 1.0, android.hidl.token 1.0,
android.system.wifi.keystore 1.0, VNDK 29, system SDK 29.
