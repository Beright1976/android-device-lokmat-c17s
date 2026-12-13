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

// Userspace end of the MediaTek thermal cooler signal protocol for the
// LOKMAT APPLLP 5 MAX (C17S). Replaces the factory /system/bin/thermald.
//
// The clean kernel sends SIGIO to the pid written in three proc files:
//   /proc/driver/thermal/clsd_pid        mtk_cooler_shutdown.c   si_code 1
//   /proc/driver/thermal/clmutt_tmd_pid  mtk_cooler_mutt.c       si_code 2, 3
//   /proc/driver/thermal/clwmtx_pid      mtk_ts_wmt.c            si_code 4,
//                                        si_errno = Wi-Fi TX limit in kbit/s
// The Wi-Fi TX limit is applied with tc exactly as the factory daemon does.
// The factory daemon also sent mediatek.intent.action.THERMAL_WARNING and
// mediatek.intent.action.THERMAL_DIAG broadcasts; their only factory
// receiver is the MediaTek BatteryWarning app, which this build does not
// carry, so those events are logged and not broadcast. See README.md.

#define LOG_TAG "thermald"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <log/log.h>
#include <logwrap/logwrap.h>

namespace {

constexpr const char* kClsdPid = "/proc/driver/thermal/clsd_pid";
constexpr const char* kClmuttTmdPid = "/proc/driver/thermal/clmutt_tmd_pid";
constexpr const char* kClwmtxPid = "/proc/driver/thermal/clwmtx_pid";
constexpr const char* kTc = "/system/bin/tc";

// si_code values (mtk_cooler_shutdown.c, mtk_cooler_mutt.c, mtk_ts_wmt.c).
constexpr int kAlertShutdown = 1;
constexpr int kAlertUlDataBack = 2;  // TMD_Alert_ULdataBack
constexpr int kAlertNoUlData = 3;    // TMD_Alert_NOULdata
constexpr int kWifiThrottle = 4;

// Lowest egress limit, in kbit/s, and the interfaces the factory throttles.
constexpr unsigned kMinWifiKbit = 1000;
constexpr const char* kWifiIfaces[] = {"wlan0", "ap0", "p2p0"};

struct Event {
    int signo;
    int code;
    int value;
};

int gEventPipe[2] = {-1, -1};

void onSigio(int, siginfo_t* info, void*) {
    // Only async-signal-safe work here: hand the event to the main loop.
    Event ev = {info->si_signo, info->si_code, info->si_errno};
    int saved = errno;
    (void)!write(gEventPipe[1], &ev, sizeof(ev));
    errno = saved;
}

// Runs "/system/bin/tc <args>" without a shell. Returns 0 on exit status 0.
int tc(const char* fmt, const char* ifname, int rate = 0) {
    char cmd[256];
    int n = snprintf(cmd, sizeof(cmd), fmt, ifname, rate);
    if (n < 0 || n >= static_cast<int>(sizeof(cmd))) {
        ALOGE("tc command too long");
        return -1;
    }
    char* argv[16];
    int argc = 0;
    argv[argc++] = const_cast<char*>(kTc);
    for (char* save = nullptr, *tok = strtok_r(cmd, " ", &save);
         tok != nullptr && argc < 15; tok = strtok_r(nullptr, " ", &save)) {
        argv[argc++] = tok;
    }
    argv[argc] = nullptr;
    int status = 0;
    if (android_fork_execvp(argc, argv, &status, true, true) != 0) return -1;
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : -1;
}

void resetQdisc(const char* ifname) {
    ALOGI("reset %s qdisc", ifname);
    tc("qdisc del dev %s root", ifname);
    tc("qdisc del dev %s ingress", ifname);
    tc("qdisc del dev ifb0 root", ifname);
}

// rate -1 removes the limit.
int throttleSetIf(const char* ifname, int rate) {
    resetQdisc(ifname);
    if (rate == -1) return 0;
    if (tc("qdisc add dev %s root handle 1: htb default 1 r2q 1000", ifname) != 0) {
        ALOGI("Failed to add root qdisc (%s)", strerror(errno));
    } else if (tc("class add dev %s parent 1: classid 1:1 htb rate %dkbit", ifname, rate) != 0) {
        ALOGI("Failed to add egress throttling class (%s)", strerror(errno));
    } else if (tc("qdisc add dev %s ingress", ifname) != 0) {
        ALOGE("Failed to add ingress qdisc (%s)", strerror(errno));
    } else {
        ALOGI("throttle_set_if success, ifn = %s", ifname);
        return 0;
    }
    resetQdisc(ifname);
    return -1;
}

bool ifaceUp(const char* ifname) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/net/%s/operstate", ifname);
    if (access(path, R_OK) != 0) return false;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGI("Can't open %s: %s", path, strerror(errno));
        return false;
    }
    char state[80] = {};
    ssize_t n = read(fd, state, sizeof(state) - 1);
    int err = errno;
    close(fd);
    if (n < 0) {
        ALOGI("Can't read %s: %s", path, strerror(err));
        return false;
    }
    if (strncmp(state, "up", 2) != 0) {
        ALOGI("%s is down!", ifname);
        return false;
    }
    return true;
}

int gCurWifiLimit = 0;

void setWifiThrottle(int requested) {
    if (requested == gCurWifiLimit) return;
    ALOGI("set_wifi_throttle cur=%d set=%d", gCurWifiLimit, requested);
    // Unsigned comparison: -1 (no limit) passes through unchanged.
    int limit = static_cast<unsigned>(requested) > kMinWifiKbit
                        ? requested : static_cast<int>(kMinWifiKbit);
    for (const char* ifname : kWifiIfaces) {
        if (ifaceUp(ifname)) throttleSetIf(ifname, limit);
    }
    gCurWifiLimit = limit;
}

void handle(const Event& ev) {
    if (ev.signo != SIGIO) {
        ALOGI("unexpected signal %d", ev.signo);
        return;
    }
    switch (ev.code) {
        case kAlertShutdown:
            ALOGI("thermal shutdown signal received, si_signo=%d, si_code=%d",
                  ev.signo, ev.code);
            break;
        case kAlertUlDataBack:
            ALOGI("thermald signal received (TMD_Alert_ULdataBack), si_signo=%d, si_code=%d",
                  ev.signo, ev.code);
            break;
        case kAlertNoUlData:
            ALOGI("thermald signal received (TMD_Alert_NOULdata), si_signo=%d, si_code=%d",
                  ev.signo, ev.code);
            break;
        case kWifiThrottle:
            setWifiThrottle(ev.value);
            break;
        default:
            ALOGI("unknown si_code %d", ev.code);
            break;
    }
}

void registerPid(const char* path, int pid) {
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("Fail to write %d to %s (%s)", pid, path, strerror(errno));
        return;
    }
    char buf[16];
    int len = snprintf(buf, sizeof(buf), "%d", pid);
    if (write(fd, buf, len) > 0) {
        ALOGI("Success to write %d to %s", pid, path);
    } else {
        ALOGE("Fail to write %d to %s (%s)", pid, path, strerror(errno));
    }
    close(fd);
}

}  // namespace

int main() {
    int pid = getpid();
    ALOGI("START %d", pid);

    if (pipe2(gEventPipe, O_CLOEXEC) != 0) {
        ALOGE("pipe2 failed: %s", strerror(errno));
        return 1;
    }

    struct sigaction sa = {};
    sa.sa_sigaction = onSigio;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGIO, &sa, nullptr) != 0) {
        ALOGE("sigaction failed: %s", strerror(errno));
        return 1;
    }

    // The handler is installed before the kernel learns the pid.
    registerPid(kClsdPid, pid);
    registerPid(kClmuttTmdPid, pid);
    registerPid(kClwmtxPid, pid);

    for (;;) {
        Event ev;
        ssize_t n = read(gEventPipe[0], &ev, sizeof(ev));
        if (n == sizeof(ev)) {
            handle(ev);
        } else if (n < 0 && errno != EINTR) {
            ALOGE("event read failed: %s", strerror(errno));
            return 1;
        }
    }
}
