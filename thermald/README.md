# thermald

Clean replacement for the factory `/system/bin/thermald`
(sha256 `7279a5da4a267ca5068c6cb12104610c39fa50b2e12add78ae737aeeaf25aad4`).
The factory behaviour below was read from that binary's disassembly and from
the clean kernel sources (`drivers/misc/mediatek/thermal/`).

## Service

Same definition as the factory `/system/etc/init/init.thermald.rc`
(sha256 `1ca63c57…3792083`): `class main`, `user system`, `group system net_admin`.
The kernel grants `CAP_NET_ADMIN` to group `net_admin`
(`security/commoncap.c:83`, `CONFIG_ANDROID_PARANOID_NETWORK=y`), which `tc` needs.
The three pid files are created `root:system` (`mtk_cooler_shutdown.c:76-77,412-419`,
`mtk_ts_wmt.c:44-45,1885-1889`, `mtk_cooler_mutt.c:215-216,1651-1654`).

## Protocol

At start the daemon installs a `SIGIO` handler, then writes its pid (decimal) to
`/proc/driver/thermal/clsd_pid`, `clmutt_tmd_pid` and `clwmtx_pid`, in that order.

| si_code | Sender | Factory action | This daemon |
|---|---|---|---|
| 1 | `mtk_cooler_shutdown.c:225-252` (cooler `mtk-cl-shutdownNN`) | broadcast `mediatek.intent.action.THERMAL_WARNING`, extra `type`=1 | log |
| 2 | `mtk_cooler_mutt.c:265-296` (`TMD_Alert_ULdataBack`) | broadcast `mediatek.intent.action.THERMAL_DIAG`, `type`=0 | log |
| 3 | `mtk_cooler_mutt.c:265-296` (`TMD_Alert_NOULdata`) | broadcast `mediatek.intent.action.THERMAL_DIAG`, `type`=1 | log |
| 4 | `mtk_ts_wmt.c:212-246`, `si_errno` = limit in kbit/s, -1 = none | Wi-Fi egress limit with `tc` | same |

Wi-Fi limit (factory functions at 0x2cc0 and 0x26f8): a request equal to the
current limit is ignored. The limit is the request when it is above 1000 as an
unsigned value (so -1 passes through), else 1000. For each of `wlan0`, `ap0`,
`p2p0` whose `/sys/class/net/<if>/operstate` starts with `up`:

```
tc qdisc del dev <if> root
tc qdisc del dev <if> ingress
tc qdisc del dev ifb0 root
# stop here when the limit is -1
tc qdisc add dev <if> root handle 1: htb default 1 r2q 1000
tc class add dev <if> parent 1: classid 1:1 htb rate <limit>kbit
tc qdisc add dev <if> ingress
```

On a failed add the three deletes run again. The kernel has
`CONFIG_NET_SCH_HTB=y`, `CONFIG_NET_SCH_INGRESS=y` and `CONFIG_IFB=y`; `tc` is
in `base_system.mk`.

## Differences from the factory binary

- Broadcasts are not sent. `THERMAL_DIAG` has one factory receiver, the
  MediaTek `BatteryWarning` app (`/system/app/BatteryWarning/BatteryWarning.apk`,
  sha256 `8b2c09992ee16932fc5469164ec0eafdc1a60560d8c30ca8a5b7d718035c93b9`,
  manifest filter for `ThermalWarningActivity`), which is not carried.
  No receiver of `THERMAL_WARNING` was found: a byte search of the extracted
  factory system and product trees matches only `thermald` and that apk, and the
  apk's manifest does not list it. Compressed archive members are not covered
  by that byte search. No AOSP 10 source in `frameworks/base` or `packages`
  refers to either action.
- The factory daemon did its work inside the signal handler. Here the handler
  only passes the event through a pipe to the main loop.
- `tc` runs without a shell through `liblogwrap`, which the factory binary
  also links.

## Policy context (factory `/vendor/etc/.tp/thermal.conf`, as found)

The factory thermal policy binds `mtk-cl-kshutdown00/01/02` (kernel
`machine_power_off`, `mtk_cooler_kshutdown.c:84-87`) and the `*-sysrst`
coolers, not `mtk-cl-shutdownNN`, so si_code 1 is not expected with the
factory policy. It binds `mtk-cl-adp-mutt`, `mtk-cl-noIMS` and `mtk-cl-mdoff`,
the source of si_code 2 and 3. si_code 4 comes from the Wi-Fi throughput
logic of the `mtktswmt` zone (`mtk_ts_wmt.c:822-1012`), which does not depend
on a policy binding.
