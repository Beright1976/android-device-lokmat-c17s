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

#include <android/hardware/light/2.0/ILight.h>
#include <hidl/Status.h>

#include <mutex>
#include <string>

namespace android {
namespace hardware {
namespace light {
namespace V2_0 {
namespace implementation {

// Light HAL for the C17S. The only light on this device is the LCD
// backlight, driven through the kernel LED class device lcd-backlight.
class Light : public ILight {
  public:
    explicit Light(const std::string& backlightPath);

    Return<Status> setLight(Type type, const LightState& state) override;
    Return<void> getSupportedTypes(getSupportedTypes_cb _hidl_cb) override;

  private:
    const std::string mBrightnessPath;
    uint32_t mMaxBrightness;
    std::mutex mLock;
};

}  // namespace implementation
}  // namespace V2_0
}  // namespace light
}  // namespace hardware
}  // namespace android
