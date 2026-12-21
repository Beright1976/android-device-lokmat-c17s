// Physical keypad gesture daemon for the LOKMAT APPLLP 5 MAX (C17S).
//
// Grabs the MediaTek keypad evdev node ("mtk-kpd") and re-emits events through
// a virtual uinput device ("c17s-kpd"):
//   - KEY_BACK (158) single tap  -> KEY_BACK (158)
//   - KEY_BACK (158) double tap  -> KEY_APPSELECT (580, Android KEYCODE_APP_SWITCH)
//   - KEY_BACK (158) long hold   -> KEY_BACK (158) held passthrough
//   - All other keys (KEY_POWER, KEY_VOLUMEUP, KEY_CAMERA, ...) -> zero-latency
//     direct passthrough.

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __ANDROID__
#define LOG_TAG "c17s_keyd"
#include <log/log.h>
#else
#define ALOGI(fmt, ...) fprintf(stderr, "I c17s_keyd: " fmt "\n", ##__VA_ARGS__)
#define ALOGW(fmt, ...) fprintf(stderr, "W c17s_keyd: " fmt "\n", ##__VA_ARGS__)
#define ALOGE(fmt, ...) fprintf(stderr, "E c17s_keyd: " fmt "\n", ##__VA_ARGS__)
#endif

#ifndef KEY_APPSELECT
#define KEY_APPSELECT 0x244
#endif

namespace {

constexpr const char* kSourceDeviceName = "mtk-kpd";
constexpr const char* kVirtualDeviceName = "c17s-kpd";
constexpr const char* kInputDir = "/dev/input";
constexpr const char* kUinputPath = "/dev/uinput";

constexpr int kDefaultDoubleTapMs = 220;
constexpr int kDefaultLongHoldMs = 300;
constexpr int kOpenRetryCount = 20;
constexpr int kOpenRetryDelayUs = 250000;

volatile sig_atomic_t g_running = 1;

void handle_signal(int) {
    g_running = 0;
}

int64_t now_ms() {
    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
}

bool emit_raw(int uinput_fd, uint16_t type, uint16_t code, int32_t value) {
    struct input_event ev {};
    ev.type = type;
    ev.code = code;
    ev.value = value;
    ssize_t n = write(uinput_fd, &ev, sizeof(ev));
    if (n != static_cast<ssize_t>(sizeof(ev))) {
        ALOGE("uinput write failed: %s", strerror(errno));
        return false;
    }
    return true;
}

void emit_key(int uinput_fd, uint16_t code, int32_t value) {
    emit_raw(uinput_fd, EV_KEY, code, value);
    emit_raw(uinput_fd, EV_SYN, SYN_REPORT, 0);
}

void emit_tap(int uinput_fd, uint16_t code) {
    emit_key(uinput_fd, code, 1);
    emit_key(uinput_fd, code, 0);
}

int open_keypad_device(char* out_path, size_t out_path_len) {
    DIR* dir = opendir(kInputDir);
    if (!dir) {
        ALOGE("opendir(%s) failed: %s", kInputDir, strerror(errno));
        return -1;
    }

    int found_fd = -1;
    struct dirent* ent = nullptr;
    while ((ent = readdir(dir)) != nullptr) {
        if (strncmp(ent->d_name, "event", 5) != 0) {
            continue;
        }
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", kInputDir, ent->d_name);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        char name[128] = {};
        if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 &&
            strcmp(name, kSourceDeviceName) == 0) {
            snprintf(out_path, out_path_len, "%s", path);
            found_fd = fd;
            break;
        }
        close(fd);
    }

    closedir(dir);
    return found_fd;
}

int create_uinput_device(int kpd_fd) {
    int ufd = open(kUinputPath, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (ufd < 0) {
        ALOGE("open(%s) failed: %s", kUinputPath, strerror(errno));
        return -1;
    }

    if (ioctl(ufd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(ufd, UI_SET_EVBIT, EV_SYN) < 0) {
        ALOGE("UI_SET_EVBIT failed: %s", strerror(errno));
        close(ufd);
        return -1;
    }

    // Mirror all EV_KEY bits exposed by mtk-kpd so passthrough keys are 1:1.
    constexpr size_t kKeyBytes = (KEY_MAX + 7) / 8 + 1;
    uint8_t key_bits[kKeyBytes] = {};
    if (ioctl(kpd_fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0) {
        ALOGW("EVIOCGBIT(EV_KEY) failed (%s); falling back to minimal key set",
              strerror(errno));
        ioctl(ufd, UI_SET_KEYBIT, KEY_POWER);
        ioctl(ufd, UI_SET_KEYBIT, KEY_BACK);
        ioctl(ufd, UI_SET_KEYBIT, KEY_VOLUMEUP);
        ioctl(ufd, UI_SET_KEYBIT, KEY_CAMERA);
    } else {
        for (int code = 0; code <= KEY_MAX; ++code) {
            if (key_bits[code / 8] & (1u << (code % 8))) {
                ioctl(ufd, UI_SET_KEYBIT, code);
            }
        }
    }

    // Always expose KEY_APPSELECT (580 -> Android Generic.kl APP_SWITCH).
    if (ioctl(ufd, UI_SET_KEYBIT, KEY_APPSELECT) < 0) {
        ALOGE("UI_SET_KEYBIT(KEY_APPSELECT) failed: %s", strerror(errno));
        close(ufd);
        return -1;
    }

    struct input_id src_id {};
    if (ioctl(kpd_fd, EVIOCGID, &src_id) < 0) {
        src_id.bustype = BUS_HOST;
        src_id.vendor = 0x2454;
        src_id.product = 0x6500;
        src_id.version = 0x0010;
    }

    struct uinput_user_dev udev {};
    snprintf(udev.name, sizeof(udev.name), "%s", kVirtualDeviceName);
    udev.id.bustype = src_id.bustype;
    udev.id.vendor = src_id.vendor;
    udev.id.product = static_cast<uint16_t>(src_id.product + 1);
    udev.id.version = src_id.version;

    if (write(ufd, &udev, sizeof(udev)) != static_cast<ssize_t>(sizeof(udev))) {
        ALOGE("write(uinput_user_dev) failed: %s", strerror(errno));
        close(ufd);
        return -1;
    }
    if (ioctl(ufd, UI_DEV_CREATE) < 0) {
        ALOGE("UI_DEV_CREATE failed: %s", strerror(errno));
        close(ufd);
        return -1;
    }

    return ufd;
}

enum class BackState {
    Idle,
    FirstDown,
    WaitSecondTap,
    SecondDown,
    PassthroughHold,
};

}  // namespace

int main(int argc, char** argv) {
    int double_tap_ms = kDefaultDoubleTapMs;
    int long_hold_ms = kDefaultLongHoldMs;

    int opt;
    while ((opt = getopt(argc, argv, "t:l:")) != -1) {
        switch (opt) {
            case 't':
                double_tap_ms = atoi(optarg);
                if (double_tap_ms < 50 || double_tap_ms > 1000) {
                    double_tap_ms = kDefaultDoubleTapMs;
                }
                break;
            case 'l':
                long_hold_ms = atoi(optarg);
                if (long_hold_ms < 100 || long_hold_ms > 2000) {
                    long_hold_ms = kDefaultLongHoldMs;
                }
                break;
            default:
                fprintf(stderr, "Usage: %s [-t double_tap_ms] [-l long_hold_ms]\n", argv[0]);
                return 2;
        }
    }

    struct sigaction sa {};
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    char kpd_path[512] = {};
    int kpd_fd = -1;
    for (int attempt = 0; attempt < kOpenRetryCount && g_running; ++attempt) {
        kpd_fd = open_keypad_device(kpd_path, sizeof(kpd_path));
        if (kpd_fd >= 0) {
            break;
        }
        usleep(kOpenRetryDelayUs);
    }
    if (kpd_fd < 0) {
        ALOGE("failed to find input device '%s'", kSourceDeviceName);
        return 1;
    }

    int uinput_fd = create_uinput_device(kpd_fd);
    if (uinput_fd < 0) {
        close(kpd_fd);
        return 1;
    }

    if (ioctl(kpd_fd, EVIOCGRAB, 1) < 0) {
        ALOGE("EVIOCGRAB(%s) failed: %s", kpd_path, strerror(errno));
        ioctl(uinput_fd, UI_DEV_DESTROY);
        close(uinput_fd);
        close(kpd_fd);
        return 1;
    }

    ALOGI("grabbed %s (%s) -> uinput '%s' (double_tap=%dms, long_hold=%dms)",
          kpd_path, kSourceDeviceName, kVirtualDeviceName, double_tap_ms, long_hold_ms);

    BackState state = BackState::Idle;
    int64_t deadline_ms = 0;

    struct pollfd pfd {};
    pfd.fd = kpd_fd;
    pfd.events = POLLIN;

    while (g_running) {
        int timeout_ms = -1;
        if (state == BackState::FirstDown || state == BackState::WaitSecondTap) {
            int64_t remaining = deadline_ms - now_ms();
            timeout_ms = remaining > 0 ? static_cast<int>(remaining) : 0;
        }

        int ret = poll(&pfd, 1, timeout_ms);
        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            ALOGE("poll failed: %s", strerror(errno));
            break;
        }

        if (ret == 0) {
            if (state == BackState::FirstDown) {
                // Held past long_hold_ms: forward real press and let release pass through.
                emit_key(uinput_fd, KEY_BACK, 1);
                state = BackState::PassthroughHold;
            } else if (state == BackState::WaitSecondTap) {
                // Single-tap window expired: emit KEY_BACK tap.
                emit_tap(uinput_fd, KEY_BACK);
                state = BackState::Idle;
            }
            continue;
        }

        if (!(pfd.revents & POLLIN)) {
            if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
                ALOGE("evdev hangup/error (revents=0x%x)", pfd.revents);
                break;
            }
            continue;
        }

        struct input_event ev {};
        ssize_t n = read(kpd_fd, &ev, sizeof(ev));
        if (n != static_cast<ssize_t>(sizeof(ev))) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            ALOGE("evdev read failed: %s", strerror(errno));
            break;
        }

        if (ev.type != EV_KEY) {
            continue;
        }

        if (ev.code != KEY_BACK) {
            // If a single-tap Back was pending, flush it before forwarding the other key.
            if (state == BackState::WaitSecondTap) {
                emit_tap(uinput_fd, KEY_BACK);
                state = BackState::Idle;
            }
            emit_key(uinput_fd, ev.code, ev.value);
            continue;
        }

        // KEY_BACK state machine.
        switch (state) {
            case BackState::Idle:
                if (ev.value == 1) {
                    state = BackState::FirstDown;
                    deadline_ms = now_ms() + long_hold_ms;
                }
                break;

            case BackState::FirstDown:
                if (ev.value == 0) {
                    state = BackState::WaitSecondTap;
                    deadline_ms = now_ms() + double_tap_ms;
                }
                break;

            case BackState::WaitSecondTap:
                if (ev.value == 1) {
                    // Second press within double-tap window -> Recents (APP_SWITCH).
                    emit_key(uinput_fd, KEY_APPSELECT, 1);
                    state = BackState::SecondDown;
                }
                break;

            case BackState::SecondDown:
                if (ev.value == 0) {
                    emit_key(uinput_fd, KEY_APPSELECT, 0);
                    state = BackState::Idle;
                }
                break;

            case BackState::PassthroughHold:
                if (ev.value == 0) {
                    emit_key(uinput_fd, KEY_BACK, 0);
                    state = BackState::Idle;
                } else if (ev.value == 2) {
                    emit_key(uinput_fd, KEY_BACK, 2);
                }
                break;
        }
    }

    // Release any synthetic held key cleanly on shutdown.
    if (state == BackState::SecondDown) {
        emit_key(uinput_fd, KEY_APPSELECT, 0);
    } else if (state == BackState::PassthroughHold) {
        emit_key(uinput_fd, KEY_BACK, 0);
    } else if (state == BackState::WaitSecondTap) {
        emit_tap(uinput_fd, KEY_BACK);
    }

    ioctl(kpd_fd, EVIOCGRAB, 0);
    ioctl(uinput_fd, UI_DEV_DESTROY);
    close(uinput_fd);
    close(kpd_fd);
    ALOGI("stopped cleanly");
    return 0;
}
