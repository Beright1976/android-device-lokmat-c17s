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

#pragma once

#include <android/hardware/thermal/1.0/IThermal.h>
#include <hidl/Status.h>

namespace android {
namespace hardware {
namespace thermal {
namespace V1_0 {
namespace implementation {

// Thermal HAL 1.0 for the C17S. Reports the same four temperatures, with
// the same sources and thresholds, as the factory thermal.mt6765 module
// (see thermal/README.md). Thermal policy and cooling stay with the
// retained factory thermal_manager and its .tp policy files.
class Thermal : public IThermal {
  public:
    Return<void> getTemperatures(getTemperatures_cb _hidl_cb) override;
    Return<void> getCpuUsages(getCpuUsages_cb _hidl_cb) override;
    Return<void> getCoolingDevices(getCoolingDevices_cb _hidl_cb) override;
};

}  // namespace implementation
}  // namespace V1_0
}  // namespace thermal
}  // namespace hardware
}  // namespace android
