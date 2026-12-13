/*
 * Copyright (C) 2026 The Black Boxx Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "android.hardware.thermal@1.0-service.c17s"

#include "Thermal.h"

#include <cctype>
#include <cinttypes>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

namespace android {
namespace hardware {
namespace thermal {
namespace V1_0 {
namespace implementation {

namespace {

struct SensorInfo {
    const char* name;
    TemperatureType type;
    const char* path;  // MTK thermal zone proc file, first line in millidegrees Celsius
    float throttling;
    float shutdown;
    float vrThrottling;
};

// Names, types, sources and thresholds as reported by the factory Thermal
// HAL (factory dumpsys thermalservice and dumpsys hardware_properties, and
// the paths in the factory thermal.mt6765 module).
const SensorInfo kSensors[] = {
        {"CPU_T", TemperatureType::CPU, "/proc/mtktz/mtktscpu", 85.0f, 117.0f, 85.0f},
        {"GPU_T", TemperatureType::GPU, "/proc/mtktz/mtktscpu", 85.0f, 117.0f, 85.0f},
        {"BAT_T", TemperatureType::BATTERY, "/proc/mtktz/mtktsbattery", 50.0f, 60.0f, 50.0f},
        {"SKIN_T", TemperatureType::SKIN, "/proc/mtktz/mtktsAP", 50.0f, 90.0f, 50.0f},
};

constexpr char kCpuPossiblePath[] = "/sys/devices/system/cpu/possible";
constexpr char kCpuOnlinePathFormat[] = "/sys/devices/system/cpu/cpu%d/online";
constexpr char kCpuUsagePath[] = "/proc/stat";

bool readMilliCelsius(const char* path, float* celsius) {
    std::string content;
    if (!base::ReadFileToString(path, &content)) {
        PLOG(ERROR) << "Cannot read " << path;
        return false;
    }
    std::string first = content.substr(0, content.find('\n'));
    int milli = 0;
    if (!base::ParseInt(base::Trim(first), &milli)) {
        LOG(ERROR) << "Cannot parse temperature in " << path;
        return false;
    }
    *celsius = milli / 1000.0f;
    return true;
}

bool isCpuOnline(int cpu) {
    char path[64];
    snprintf(path, sizeof(path), kCpuOnlinePathFormat, cpu);
    std::string value;
    if (!base::ReadFileToString(path, &value)) {
        // cpu0 has no online file on some kernels because it cannot go offline.
        return cpu == 0;
    }
    return base::Trim(value) == "1";
}

}  // namespace

Return<void> Thermal::getTemperatures(getTemperatures_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    std::vector<Temperature> temperatures;

    for (const auto& sensor : kSensors) {
        float value = NAN;
        if (!readMilliCelsius(sensor.path, &value)) {
            status.code = ThermalStatusCode::FAILURE;
            status.debugMessage = std::string("Cannot read ") + sensor.path;
        }
        Temperature t;
        t.type = sensor.type;
        t.name = sensor.name;
        t.currentValue = value;
        t.throttlingThreshold = sensor.throttling;
        t.shutdownThreshold = sensor.shutdown;
        t.vrThrottlingThreshold = sensor.vrThrottling;
        temperatures.push_back(t);
    }

    _hidl_cb(status, temperatures);
    return Void();
}

Return<void> Thermal::getCpuUsages(getCpuUsages_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    std::vector<CpuUsage> usages;

    std::string possible;
    int maxCpu = -1;
    if (base::ReadFileToString(kCpuPossiblePath, &possible)) {
        // Format "0-7".
        std::string range = base::Trim(possible);
        size_t dash = range.find('-');
        std::string last = dash == std::string::npos ? range : range.substr(dash + 1);
        base::ParseInt(last, &maxCpu);
    }
    if (maxCpu < 0) {
        status.code = ThermalStatusCode::FAILURE;
        status.debugMessage = std::string("Cannot parse ") + kCpuPossiblePath;
        _hidl_cb(status, usages);
        return Void();
    }
    usages.resize(maxCpu + 1);
    for (int i = 0; i <= maxCpu; i++) {
        usages[i].name = "CPU" + std::to_string(i);
        usages[i].active = 0;
        usages[i].total = 0;
        usages[i].isOnline = false;
    }

    std::ifstream stat(kCpuUsagePath);
    if (!stat.is_open()) {
        status.code = ThermalStatusCode::FAILURE;
        status.debugMessage = std::string("Cannot open ") + kCpuUsagePath;
        _hidl_cb(status, usages);
        return Void();
    }
    std::string line;
    while (std::getline(stat, line)) {
        // Per-CPU lines only: "cpuN user nice system idle ...".
        if (line.size() < 4 || line.compare(0, 3, "cpu") != 0 || !isdigit(line[3])) continue;
        int cpu = -1;
        uint64_t user = 0, nice = 0, system = 0, idle = 0;
        if (sscanf(line.c_str(), "cpu%d %" SCNu64 " %" SCNu64 " %" SCNu64 " %" SCNu64, &cpu,
                   &user, &nice, &system, &idle) != 5) {
            status.code = ThermalStatusCode::FAILURE;
            status.debugMessage = "Cannot parse " + line;
            continue;
        }
        if (cpu < 0 || cpu > maxCpu) continue;
        usages[cpu].active = user + nice + system;
        usages[cpu].total = user + nice + system + idle;
    }
    for (int i = 0; i <= maxCpu; i++) {
        usages[i].isOnline = isCpuOnline(i);
    }

    _hidl_cb(status, usages);
    return Void();
}

Return<void> Thermal::getCoolingDevices(getCoolingDevices_cb _hidl_cb) {
    // The factory HAL reported no cooling devices; cooling is controlled by
    // the retained factory thermal policy.
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    _hidl_cb(status, {});
    return Void();
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace thermal
}  // namespace hardware
}  // namespace android
