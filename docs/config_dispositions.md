# Factory configuration dispositions

## Platform features (`/vendor/etc/permissions`)

25 factory files are byte-identical to AOSP 10 `frameworks/native/data/etc` and are installed from there (`device.mk`).

| Factory file | This build |
|---|---|
| `android.hardware.vulkan.compute.xml`, `.level.xml`, `.version.xml` | Same features as AOSP `android.hardware.vulkan.compute-0.xml`, `level-0.xml`, `version-1_1.xml` (4198400 = 1.1.0); installed under the AOSP names |
| `android.hardware.camera.xml` (sha256 `bf6cfa49449430b36c9b250f567d25ccdef79046b2721ec40a169f6137515680`) | Same feature set as the union of AOSP `android.hardware.camera.flash-autofocus.xml`, `front.xml`, `full.xml`, `raw.xml`, which are installed |
| `android.hardware.microphone.xml` (sha256 `f63957b7…d1ae1d8f`) | Not carried: the feature is declared by `handheld_core_hardware.xml:37` |
| `android.hardware.sensor.stepcounter.xml`, `stepdetector.xml` | Not carried: this build has no sensors HAL (`vintf_dispositions.md`, sensors 2.0) |
| `pms_sysapp_removable_system_list.txt`, `pms_sysapp_removable_vendor_list.txt` | Not carried: no AOSP 10 reader |

Open boundary: `handheld_core_hardware.xml` (factory and AOSP, identical) declares `android.hardware.sensor.accelerometer` and `android.hardware.sensor.compass`; no sensors HAL serves them in this build.

## Input

The factory `/system/usr/keylayout` and `/system/usr/idc` files are byte-identical to AOSP 10 `frameworks/base/data/keyboards`, except `idc/rotary-encoder.idc` (sha256 `a895dd1c146fc916964fceb526e04d484122186cb12d0bc6afacfb3cbbd6d48f`, `device.type = rotaryEncoder`), which has no AOSP source and is not carried. There is no factory `/vendor/usr`. The device uses AOSP `Generic.kl`.

## Media codecs

The factory `media_codecs.xml` lists MediaTek OMX and Google OMX codecs; its `media_codecs_c2.xml` is empty. MTK hardware codecs are excluded in the vendor tree. This build uses the Codec 2.0 software codecs of the media.swcodec APEX, which installs its own list (`/apex/com.android.media.swcodec/etc/media_codecs.xml`, read first by `Codec2InfoBuilder.cpp:324-326`). No vendor codec list is installed.

## Bluetooth name

`bluetooth/bdroid_buildcfg.h` sets `BTM_DEF_LOCAL_NAME "APPLLP_5_MAX"`, the factory `ro.product.bt.name` (vendor `build.prop:63`).

## SurfaceFlinger configstore

Values decoded from the factory configstore service are in `BoardConfig.mk` (Display section).
