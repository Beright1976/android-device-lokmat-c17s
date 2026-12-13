# Recovery partition handling

## How AOSP 10 rewrites recovery on this device

The device is non-A/B with its own recovery partition
(`BOARD_RECOVERYIMAGE_PARTITION_SIZE := 33554432`) and a recovery DTBO
(`BOARD_INCLUDE_RECOVERY_DTBO := true`), so AOSP builds a recovery-from-boot
patch with bsdiff (`build/make/core/Makefile:2278-2297`).

| Build output | Contains `/system/bin/install-recovery.sh` and `/system/recovery-from-boot.p` |
| --- | --- |
| `make systemimage` (`out/target/product/c17s/system.img`) | No. The patch is built in `obj/PACKAGING/recovery_patch_intermediates` only, for the size check (`Makefile:2284-2303`). |
| target-files and anything made from it (signed images, `img_from_target_files`, OTA packages) | Yes. `make_recovery_patch` writes both into `SYSTEM/` (`Makefile:4058`; `releasetools/common.py:2228-2325`). |

`system/core/rootdir/init.rc:848` always defines `service flash_recovery
/system/bin/install-recovery.sh` (class main, oneshot). When the script is
present it checks the recovery partition's SHA-1 and, if it differs, rebuilds
the build's own recovery from boot and the patch, replacing whatever recovery
is installed. When the script is absent, init logs that it cannot start the
service and nothing is written.

The factory build had the same mechanism: factory
`/system/bin/install-recovery.sh` targets
`EMMC:/dev/block/platform/bootdevice/by-name/recovery:33554432:c9cd52c568ed510fd98f06601124c58fd73b4f26`.

## Decision

- **Development.** Images are flashed from `out/target/product/c17s`
  (`make`), whose `system.img` has no install-recovery script, so an installed
  TWRP stays in place. This is checked on each image build (`system.img` must
  not contain `bin/install-recovery.sh` or `recovery-from-boot.p`).
- **Release.** The AOSP mechanism is left unchanged in the signed
  target-files path. A release build restores its own signed recovery on boot,
  as AOSP and the factory do. Which recovery ships in the release (the clean
  AOSP recovery or the clean TWRP product) is decided when the release signing
  script is written; the patch then targets that image.
- No build variable or init change is made for this. The two behaviours follow
  from which build path produced the images.

The script runs in the `install_recovery` domain, which writes
`recovery_block_device` and reads `boot_block_device`. Those labels come from
the factory `vendor_file_contexts` (`/dev/block/platform/bootdevice/by-name/...`)
and are carried in `sepolicy/vendor/factory/file_contexts`.

## TWRP and /data

The factory-built TWRP uses the factory Keymaster. This build uses the AOSP
software Keymaster 4.0 (`android.hardware.keymaster@4.0-service`) and
file-based encryption (`fileencryption=aes-256-xts:aes-256-cts`,
`rootdir/etc/fstab.mt6765`), so the factory TWRP cannot decrypt `/data` written
by this build. It remains usable for flashing and for raw image backups of
partitions other than `/data`.

The clean TWRP product needs the same Keymaster implementation, the same
fstab encryption options, and the same vold/keystore key handling as the ROM
to decrypt `/data`. Whether that works is an on-device check.
