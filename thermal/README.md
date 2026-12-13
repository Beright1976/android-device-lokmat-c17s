# Thermal HAL: factory evidence

The factory Thermal HAL was android.hardware.thermal@1.0-service over the
closed module /vendor/lib64/hw/thermal.mt6765.so ("MTK Thermal HAL").

| Sensor | Type | Source | Throttling | Shutdown | VR throttling |
| :--- | :--- | :--- | ---: | ---: | ---: |
| CPU_T | CPU | /proc/mtktz/mtktscpu | 85.0 | 117.0 | 85.0 |
| GPU_T | GPU | /proc/mtktz/mtktscpu | 85.0 | 117.0 | 85.0 |
| BAT_T | BATTERY | /proc/mtktz/mtktsbattery | 50.0 | 60.0 | 50.0 |
| SKIN_T | SKIN | /proc/mtktz/mtktsAP | 50.0 | 90.0 | 50.0 |

- Names and types: factory `dumpsys thermalservice`
  (live_capture_C17S/sec06_power_thermal_charging/04_dumpsys_thermalservice.txt):
  CPU_T type 0, GPU_T type 1, BAT_T type 2, SKIN_T type 3, "ThermalHAL 1.0
  connected: yes", no cooling devices.
- Thresholds: factory `dumpsys hardware_properties` (10_dumpsys_hardware_properties.txt).
- Sources: the strings of the factory thermal.mt6765.so name exactly three
  files, /proc/mtktz/mtktscpu, /proc/mtktz/mtktsbattery and
  /proc/mtktz/mtktsAP. The factory capture shows CPU_T and GPU_T always
  equal (34.0/34.0, 38.3/38.3), which is consistent with both coming from
  mtktscpu.
- The first line of each /proc/mtktz file is the zone temperature in
  millidegrees Celsius (clean kernel
  drivers/misc/mediatek/thermal/mtk_thermal_monitor.c, _mtkthermal_tz_read).
- CPU usage: per-core figures from /proc/stat and the online state of each
  possible CPU, as in the factory module (/proc/stat,
  /sys/devices/system/cpu/possible).

Thermal policy and cooling are not part of the HAL: they stay with the
retained factory thermal_manager, thermal and thermalloadalgod daemons and
the factory .tp policy files.
