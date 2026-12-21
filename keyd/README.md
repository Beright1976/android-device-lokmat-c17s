# c17s_keyd

Physical keypad gesture daemon for the LOKMAT APPLLP 5 MAX (`C17S`).

## Purpose

The C17S exposes two physical side buttons via the MediaTek keypad (`mtk-kpd`, `KEY_POWER` = `116` and `KEY_BACK` = `158`). AOSP 10 natively supports double-tap on `KEYCODE_POWER` (Camera) and `KEYCODE_HOME`, but not on `KEYCODE_BACK`.

`c17s_keyd` runs in `/vendor/bin/c17s_keyd` as `system:input` (no root required), grabs `mtk-kpd` via `EVIOCGRAB`, and re-emits events through a virtual `uinput` device (`c17s-kpd`) with the same `BUS_HOST` identity so Android classifies it as an internal keypad using `Generic.kl`:

| Physical Input | Emitted Linux Keycode | Android Action |
| :--- | :--- | :--- |
| `KEY_POWER` (any) | `KEY_POWER` (`116`) | Immediate zero-latency passthrough (wake/sleep, double-tap Camera, long-press Power menu) |
| `KEY_BACK` single tap | `KEY_BACK` (`158`) | Back (`KEYCODE_BACK`) |
| `KEY_BACK` double tap (≤ 220 ms) | `KEY_APPSELECT` (`580`) | Recents (`KEYCODE_APP_SWITCH`) |
| `KEY_BACK` long hold (≥ 300 ms) | `KEY_BACK` (`158`) held | Real press/hold/release passthrough |

## Options

- `-t <ms>`: double-tap window in milliseconds (default `220`, valid `50..1000`).
- `-l <ms>`: long-hold threshold in milliseconds (default `300`, valid `100..2000`).
