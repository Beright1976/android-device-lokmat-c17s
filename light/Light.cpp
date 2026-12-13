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

#define LOG_TAG "android.hardware.light@2.0-service.c17s"

#include "Light.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

namespace android {
namespace hardware {
namespace light {
namespace V2_0 {
namespace implementation {

namespace {

constexpr uint32_t kDefaultMaxBrightness = 255;

// Perceived brightness of an ARGB colour (ITU-R BT.601 luma weights,
// as used by the AOSP legacy lights modules).
uint32_t rgbToBrightness(uint32_t color) {
    uint32_t r = (color >> 16) & 0xff;
    uint32_t g = (color >> 8) & 0xff;
    uint32_t b = color & 0xff;
    return (77 * r + 150 * g + 29 * b) >> 8;
}

}  // namespace

Light::Light(const std::string& backlightPath)
    : mBrightnessPath(backlightPath + "/brightness"), mMaxBrightness(kDefaultMaxBrightness) {
    std::string value;
    uint32_t max = 0;
    if (base::ReadFileToString(backlightPath + "/max_brightness", &value) &&
        base::ParseUint(base::Trim(value), &max) && max > 0) {
        mMaxBrightness = max;
    } else {
        LOG(WARNING) << "Cannot read " << backlightPath << "/max_brightness, using "
                     << kDefaultMaxBrightness;
    }
}

Return<Status> Light::setLight(Type type, const LightState& state) {
    if (type != Type::BACKLIGHT) {
        return Status::LIGHT_NOT_SUPPORTED;
    }
    uint32_t brightness = rgbToBrightness(state.color);
    if (mMaxBrightness != kDefaultMaxBrightness) {
        brightness = brightness * mMaxBrightness / kDefaultMaxBrightness;
    }

    std::lock_guard<std::mutex> lock(mLock);
    if (!base::WriteStringToFile(std::to_string(brightness), mBrightnessPath)) {
        PLOG(ERROR) << "Cannot write " << mBrightnessPath;
        return Status::UNKNOWN;
    }
    return Status::SUCCESS;
}

Return<void> Light::getSupportedTypes(getSupportedTypes_cb _hidl_cb) {
    _hidl_cb({Type::BACKLIGHT});
    return Void();
}

}  // namespace implementation
}  // namespace V2_0
}  // namespace light
}  // namespace hardware
}  // namespace android
