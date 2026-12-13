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

`handheld_core_hardware.xml` (factory and AOSP, identical) declares `android.hardware.sensor.accelerometer` and `android.hardware.sensor.compass`. `configs/permissions/c17s_unavailable_features.xml` removes both through AOSP `<unavailable-feature>` (`SystemConfig.java:629-641`, applied after all files are read at `:976-978`).

Sensor evidence (hardware Twin):

- Factory live sensor list (`live_capture_C17S/sec07_coprocessor_sensors_stylus/03_dumpsys_sensorservice.txt@L8-L32`): 10 sensors, all vendor MTK: ACCELEROMETER, LIGHT, PRESSURE, AMBIENT_TEMPERATURE, STEP_DETECTOR, STEP_COUNTER, HEART_RATE, TILT_DETECTOR, HEART_BEAT, STEP_DETECTOR_WAKEUP. No magnetometer.
- Factory kernel configuration (`live_capture_C17S/sec01_silicon_platform/08_kernel_config.txt`): `CONFIG_CUSTOM_KERNEL_MAGNETOMETER` not set (L1422); `CONFIG_CUSTOM_KERNEL_ACCELEROMETER=y` (L1404) with no accelerometer chip driver set; `CONFIG_SENSORS_WIITE_CORP_PIX_MCU=y` (L1811).
- Factory live I2C devices (`live_capture_C17S/sec04_interconnects_buses_dma/01_bus_device_driver_devicetree_map.txt@L84-L97`): no accelerometer or magnetometer on an application-processor I2C bus. The companion MCU is at 4-0050 (driver `wiite_corp`).
- Factory kernel symbols (`c17s_HW_Database_shard_logs_and_kallsyms_part01.txt`): `nrf_ctrl_acc_register`, `nrf_ctrl_gsensor_get_data`, `nrf_ctrl_step_c_get_data`, `nrf_ctrl_baro_get_data`, `nrf_ctrl_tilt_*`, `nrf_ctrl_hrs_*` and others, next to `acc_driver_add` and `acc_data_report` of the MTK sensors-1.0 framework.

Compass: no magnetometer exists in the factory build. Accelerometer: present and working in the factory build; its data reached Android from the PixArt companion MCU through the Wiite `nrf_ctrl` kernel bridge into MTK sensors-1.0. The clean kernel has the sensors-1.0 framework (`CONFIG_CUSTOM_KERNEL_ACCELEROMETER=y`, `CONFIG_CUSTOM_KERNEL_STEP_COUNTER=y`) and no bridge. The accelerometer line is removed when a clean bridge and sensors HAL serve it.

## Input

The factory `/system/usr/keylayout` and `/system/usr/idc` files are byte-identical to AOSP 10 `frameworks/base/data/keyboards`, except `idc/rotary-encoder.idc` (sha256 `a895dd1c146fc916964fceb526e04d484122186cb12d0bc6afacfb3cbbd6d48f`, `device.type = rotaryEncoder`), which has no AOSP source and is not carried. There is no factory `/vendor/usr`. The device uses AOSP `Generic.kl`.

## Media codecs

The factory `media_codecs.xml` lists MediaTek OMX and Google OMX codecs; its `media_codecs_c2.xml` is empty. MTK hardware codecs are excluded in the vendor tree. This build uses the Codec 2.0 software codecs of the media.swcodec APEX, which installs its own list (`/apex/com.android.media.swcodec/etc/media_codecs.xml`, read first by `Codec2InfoBuilder.cpp:324-326`). No vendor codec list is installed.

## Bluetooth name

`bluetooth/bdroid_buildcfg.h` sets `BTM_DEF_LOCAL_NAME "APPLLP_5_MAX"`, the factory `ro.product.bt.name` (vendor `build.prop:63`).

## SurfaceFlinger configstore

Values decoded from the factory configstore service are in `BoardConfig.mk` (Display section).
