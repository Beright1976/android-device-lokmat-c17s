/*
 * Copyright (C) 2020 The Android Open Source Project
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

// HIDL wrapper from AOSP android11-release
// hardware/interfaces/gatekeeper/1.0/software/SoftGateKeeperDevice.cpp,
// with buffer handling written for the Android 10 libgatekeeper message API
// (SizedBuffer with buffer/length members and pointer-taking request
// constructors), following Android 10 system/core/gatekeeperd/SoftGateKeeperDevice.cpp.

#include "SoftGateKeeperDevice.h"
#include "SoftGateKeeper.h"

#include <string.h>

#include <limits>

using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::gatekeeper::V1_0::GatekeeperStatusCode;
using ::gatekeeper::EnrollRequest;
using ::gatekeeper::EnrollResponse;
using ::gatekeeper::ERROR_NONE;
using ::gatekeeper::ERROR_RETRY;
using ::gatekeeper::SizedBuffer;
using ::gatekeeper::VerifyRequest;
using ::gatekeeper::VerifyResponse;

namespace android {

namespace {

// Copies vec into buf. An empty or oversized vector leaves buf empty.
void hidl_vec2sized_buffer(const hidl_vec<uint8_t>& vec, SizedBuffer* buf) {
    if (vec.size() == 0 || vec.size() > std::numeric_limits<uint32_t>::max()) return;
    buf->buffer.reset(new uint8_t[vec.size()]);
    buf->length = static_cast<uint32_t>(vec.size());
    memcpy(buf->buffer.get(), vec.data(), vec.size());
}

hidl_vec<uint8_t> sized_buffer2hidl_vec(const SizedBuffer& buf) {
    if (buf.buffer.get() == nullptr || buf.length == 0) return {};
    return hidl_vec<uint8_t>(buf.buffer.get(), buf.buffer.get() + buf.length);
}

}  // namespace

Return<void> SoftGateKeeperDevice::enroll(uint32_t uid,
                                          const hidl_vec<uint8_t>& currentPasswordHandle,
                                          const hidl_vec<uint8_t>& currentPassword,
                                          const hidl_vec<uint8_t>& desiredPassword,
                                          enroll_cb _hidl_cb) {
    if (desiredPassword.size() == 0) {
        _hidl_cb({GatekeeperStatusCode::ERROR_GENERAL_FAILURE, 0, {}});
        return {};
    }

    SizedBuffer desired_password_buffer;
    SizedBuffer current_password_handle_buffer;
    SizedBuffer current_password_buffer;
    hidl_vec2sized_buffer(desiredPassword, &desired_password_buffer);
    // The current password and its handle are used only together.
    if (currentPasswordHandle.size() != 0 && currentPassword.size() != 0) {
        hidl_vec2sized_buffer(currentPasswordHandle, &current_password_handle_buffer);
        hidl_vec2sized_buffer(currentPassword, &current_password_buffer);
    }

    EnrollRequest request(uid, &current_password_handle_buffer, &desired_password_buffer,
                          &current_password_buffer);
    EnrollResponse response;
    impl_->Enroll(request, &response);

    if (response.error == ERROR_RETRY) {
        _hidl_cb({GatekeeperStatusCode::ERROR_RETRY_TIMEOUT, response.retry_timeout, {}});
    } else if (response.error != ERROR_NONE) {
        _hidl_cb({GatekeeperStatusCode::ERROR_GENERAL_FAILURE, 0, {}});
    } else {
        // Android 10 GateKeeperMessage() leaves retry_timeout uninitialized on ERROR_NONE.
        _hidl_cb({GatekeeperStatusCode::STATUS_OK, 0,
                  sized_buffer2hidl_vec(response.enrolled_password_handle)});
    }
    return {};
}

Return<void> SoftGateKeeperDevice::verify(uint32_t uid, uint64_t challenge,
                                          const hidl_vec<uint8_t>& enrolledPasswordHandle,
                                          const hidl_vec<uint8_t>& providedPassword,
                                          verify_cb _hidl_cb) {
    if (enrolledPasswordHandle.size() == 0) {
        _hidl_cb({GatekeeperStatusCode::ERROR_GENERAL_FAILURE, 0, {}});
        return {};
    }

    SizedBuffer password_handle_buffer;
    SizedBuffer provided_password_buffer;
    hidl_vec2sized_buffer(enrolledPasswordHandle, &password_handle_buffer);
    hidl_vec2sized_buffer(providedPassword, &provided_password_buffer);

    VerifyRequest request(uid, challenge, &password_handle_buffer, &provided_password_buffer);
    VerifyResponse response;
    impl_->Verify(request, &response);

    if (response.error == ERROR_RETRY) {
        _hidl_cb({GatekeeperStatusCode::ERROR_RETRY_TIMEOUT, response.retry_timeout, {}});
    } else if (response.error != ERROR_NONE) {
        _hidl_cb({GatekeeperStatusCode::ERROR_GENERAL_FAILURE, 0, {}});
    } else {
        // Android 10 GateKeeperMessage() leaves retry_timeout uninitialized on ERROR_NONE.
        _hidl_cb({response.request_reenroll ? GatekeeperStatusCode::STATUS_REENROLL
                                            : GatekeeperStatusCode::STATUS_OK,
                  0, sized_buffer2hidl_vec(response.auth_token)});
    }
    return {};
}

Return<void> SoftGateKeeperDevice::deleteUser(uint32_t /*uid*/, deleteUser_cb _hidl_cb) {
    _hidl_cb({GatekeeperStatusCode::ERROR_NOT_IMPLEMENTED, 0, {}});
    return {};
}

Return<void> SoftGateKeeperDevice::deleteAllUsers(deleteAllUsers_cb _hidl_cb) {
    _hidl_cb({GatekeeperStatusCode::ERROR_NOT_IMPLEMENTED, 0, {}});
    return {};
}

}  // namespace android
