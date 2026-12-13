# Kernel prebuilts

These files are the locked clean kernel build. They are copied byte for byte
from `out_kernel_c17s/audit_bundle/` and match that bundle's `SHA256SUMS`.

- Kernel repository: `android_kernel_lokmat_mt6765`, branch `c17s-aosp10`, HEAD `6ee191456`.
- `Image.gz-dtb`: kernel with appended dtb, the boot image kernel section.
- `dtb.img`: DT table holding `mt6765.dtb`, the boot image header v2 dtb section (factory boot.bin uses the same DT table format).
- `dtbo.img`: DT table holding `c17s.dtbo`, flashed to `dtbo` and carried as the recovery dtbo.
- `modules/`: the five modules factory loads from `/vendor/lib/modules` (`wmt_drv`, `wmt_chrdev_wifi`, `wlan_drv_gen4m`, `bt_drv`, `gps_drv`), signed with the project module key (SPKI `68e7f2777ff42174cf02561874b1f1d81eacca241821276f73e008c25234d642`), vermagic `4.9.190+ SMP preempt mod_unload modversions aarch64`.

Not carried:
- `tcp_htcp.ko` and `tcp_westwood.ko` are built by the clean kernel as modules, but the factory vendor partition ships no such modules.
- Factory `fpsgo.ko`, `met.ko` and `fmradio_drv.ko` (referenced by factory init rc) have no clean source build.

Verify with `sha256sum -c SHA256SUMS` in this directory.
