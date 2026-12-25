# Gatekeeper HAL provenance

| File | Origin |
| :--- | :--- |
| SoftGateKeeper.h | Android 10 system/core/gatekeeperd/SoftGateKeeper.h in ~/aosp10 (system/core at e26e603c41cc501b11622e8bf9ac8312532befc0), with `IsHardwareBacked()` returning `true` inside `password_handle_t` so Android 10 `gatekeeperd.cpp:183,284` routes `verifyChallenge()` to this HIDL HAL instead of forcing an infinite `STATUS_REENROLL` loop |
| SoftGateKeeperDevice.h | AOSP android11-release hardware/interfaces/gatekeeper/1.0/software/SoftGateKeeperDevice.h (git blob 17b474e4aa05f3f0b06beff283282bab5d74cce4), unchanged |
| service.cpp | AOSP android11-release .../software/service.cpp (blob a48a964c08789a752db97ff91baf211bad621611), unchanged |
| android.hardware.gatekeeper@1.0-service.software.rc | AOSP android11-release (blob 60cb96c915395d2c5bb3836d71d142a72b577bfc), unchanged |
| android.hardware.gatekeeper@1.0-service.software.xml | AOSP android11-release (blob 19714a83b7886d44595d3983103379241a5fe861), unchanged |
| SoftGateKeeperDevice.cpp | AOSP android11-release .../software/SoftGateKeeperDevice.cpp (blob d7a0b46ee61bf1392cf981830b6aa94b3470b938), with buffer handling and explicit `0` `ERROR_NONE` timeout written for the Android 10 `libgatekeeper` API (`GateKeeperMessage()` does not zero `retry_timeout` in Android 10) |
| Android.bp | AOSP android11-release .../software/Android.bp (blob 24c81f60553b5abaea71491fc83735540a5fc212), plus libhidltransport (separate from libhidlbase in Android 10) and without the unused libhardware |

Behaviour is the same as gatekeeperd's own fallback in Android 10 when no
Gatekeeper HAL is present (system/core/gatekeeperd/gatekeeperd.cpp:64-69):
the password is hashed with scrypt (N=16384, r=8, p=1) and a random salt,
failure records are kept in memory, and the auth token HMAC key is all
zeros (SoftGateKeeper.h, constructor and ComputeSignature). This is the
software Gatekeeper the plan calls for; it gives no hardware-backed
protection. The compatibility matrix level 4 requires IGatekeeper/default
(hardware/interfaces/compatibility_matrices/compatibility_matrix.4.xml,
optional="false"), so a HAL is declared rather than relying on the
gatekeeperd fallback.
