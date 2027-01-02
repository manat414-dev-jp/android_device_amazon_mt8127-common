# Amazon MT8127 Common Device Tree (LineageOS 16.0 / Android 9 Pie)

Shared **LineageOS 16.0 (Android 9 / Pie)** device configuration for Amazon MT8127 32-bit tablets (target: **Fire 7 7th Gen, 2017 — `austin`**), ported from the verified **LineageOS 15.1 (v9)** tree and grounded in `cm14-mt8127`, `Yanny57` bring-up notes, and local Fire OS `55.6.5.9` firmware analysis.

> **Blob-Free Repository**: No proprietary binaries (`.so`, `.bin`, `.fw`, `.img`, `.ko`, `.apk`, `vendor/`) are stored in this repository. All vendor blobs must be extracted locally from your own Fire OS `55.6.5.9` device or stock `.bin` using `extract-files.sh`.

## Baseline Status (Carried Over from Verified LOS 15.1 v9)
- **Working on LOS 15.1 v9**: Boot, Wi-Fi (2.4 GHz `CONSYS_8127`), Bluetooth (`MT6627`), Audio, Camera (rear/front HAL1, `0` ANRs, clean `416 ms` teardown, `libdpframework`/`libcamdrv` symbolic `tile_*` fix, `/dev/MTK_SMI` `drmrpc`), Mali-450 r4p0 graphics (`250 ms` idle timer, Gralloc0 FB slot-skip fix, `debug.hwui.use_partial_updates=false`, `17.75 MiB` Mali mem), `cpuset_allow_attach` (`SchedPolicy` `-EACCES`: `29` -> `0`), microG signature spoofing, `568 MiB` free RAM at idle, `2` benign `avc: denied`.
- **Known Limitations**:
  - `android.hardware.sensors@1.0-impl` is **disabled** (`mt8127.mk`, `manifest.xml`) because stock `sensors.mt8127.so` reports HAL version `0 < SENSORS_DEVICE_API_VERSION_1_3` (auto-rotate / accelerometer unavailable until a 1.3 wrapper HAL is added).
  - `graphics.composer@2.1` is **omitted** (`TARGET_USES_HWC2 := false`, using `SurfaceFlinger_hwc1` -> `hwcomposer.mt8127.so` directly; re-check after LOS 16.0 sync).
  - `SELinux` runs `permissive` during bring-up (`BOARD_KERNEL_CMDLINE` in `BoardConfigCommon.mk`).
  - `ro.adb.secure=0` and `persist.sys.disable_rescue=true` are **temporary bring-up settings** — revert before any public release build.
  - `BUILD_FINGERPRINT` in `austin/lineage_austin.mk` retains the stock Fire OS `5.1.1/LVY48F` fingerprint for compatibility; disclose this in public releases.

## Key Architecture Decisions (LOS 16.0)
- **32-bit ARMv7 (`armv7-a-neon` / `cortex-a7`)**, `TARGET_USES_64_BIT_BINDER := false`.
- **Non-Treble (`PRODUCT_FULL_TREBLE_OVERRIDE` unset)**: Keeps the stock 8 GB eMMC layout (`/system` = `1,200 MiB`, `/vendor` symlinked to `/system/vendor`) with no destructive repartitioning.
- **Legacy HIDL VINTF (`manifest.xml` + `compatibility_matrix.xml`)**:
  - `passthrough arch="32"`: `audio@2.0`, `audio.effect@2.0`, `bluetooth@1.0`, `camera.provider@2.4` (`legacy/0`), `graphics.allocator@2.0`, `graphics.mapper@2.0`, `keymaster@3.0`, `light@2.0`, `memtrack@1.0`, `power@1.0`, `renderscript@1.0`.
  - `hwbinder`: `cas@1.0`, `configstore@1.0`, `drm@1.0`, `health@2.0`, `media.omx@1.0`, `wifi@1.0`, `wifi.supplicant@1.0`.
  - Disabled/omitted: `sensors@1.0` (needs 1.3 wrapper), `graphics.composer@2.1` (`TARGET_USES_HWC2 := false`), `usb@1.0` (micro-USB gadget uses `init.mt8127.usb.rc`), hardware gatekeeper (Pie `gatekeeperd` software fallback).
- **SELinux & Seccomp**: `BOARD_SEPOLICY_VERS := 28.0` (Android 9 / Pie; kernel 3.10.108 supports up to `30`).
- **Kernel**: `kernel/amazon/mt8127-common` (`lineage-16.0`) **MUST be compiled with GCC 4.8 (`arm-eabi-4.8`)** — GCC 4.9+ resets early in boot on MT8127. Stock `55.6.5.9` `boot.img` uses a plain `ANDROID!` v0 header with **no** 512-byte MTK kernel/ramdisk headers.
- **Shims**: All **21** `TARGET_LD_SHIM_LIBS` entries and **11** `libshim_*` modules are retained from LOS 15.1.
- **Debloat / Low-RAM**: Keeps `RemoveAustinBloat`, `go_defaults.mk`, `WITH_DEXPREOPT ?= false`, `MALLOC_SVELTE := true`, and `debug.hwui.use_partial_updates=false`.

## Flashing Warning (`amonet`)
On `amonet`-unlocked Fire 7 (`austin`), **never flash raw `boot.img` with `dd` or `fastboot`**. Always flash via **TWRP zips** so the `microloader` shim (`0x0..0x3FF`) stays intact.

## Extracting Proprietary Blobs Locally
From inside a LineageOS 16.0 source tree (after cloning `device/amazon/mt8127-common`, `device/amazon/austin`, and `kernel/amazon/mt8127-common` on `lineage-16.0`):

```bash
# Option A: From connected device over adb
./device/amazon/mt8127-common/extract-files.sh
./device/amazon/austin/extract-files.sh

# Option B: From an already-extracted /system dump directory
./device/amazon/mt8127-common/extract-files.sh /path/to/system_dump
./device/amazon/austin/extract-files.sh /path/to/system_dump

# Option C: Directly from the local Fire OS 55.6.5.9 .bin (requires python3, unzip, debugfs, sdat2img.py)
./device/amazon/mt8127-common/extract-files.sh "/path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
./device/amazon/austin/extract-files.sh "/path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
```

Do **not** commit or push any extracted files or `vendor/` directories.

## Applying Required Source Patches
See [`patches/README.md`](patches/README.md) for all 6 patches (`bionic`, `frameworks/base`, `hardware/interfaces`, `system/bt`), Android 9 (Pie) rebase notes, and the `microG` `FAKE_PACKAGE_SIGNATURE` disclosure.

## Items to Re-Check After `sync-los16` Completes
1. `prebuilts/gcc/linux-x86/arm/arm-eabi-4.8/bin` availability (if removed, point `KERNEL_TOOLCHAIN` to a local `arm-eabi-4.8`).
2. `build/make/core/config.mk` & `PRODUCT_COMPATIBILITY_MATRIX_LEVEL` for non-Treble mode.
3. `frameworks/native` `TARGET_USES_HWC2 := false` (`SurfaceFlinger_hwc1`) existence on `lineage-16.0`.
4. `android.hardware.health@2.0-service` vs `libhealthd.lineage` and `android.hardware.configstore@1.1-service` vs `@1.0-service`.
5. `build/make/target/product/base.mk` `android.hardware.cas@1.0-service` status.
6. `assemble_vintf` / `checkvintf` validation of `manifest.xml` & `compatibility_matrix.xml`.
7. `external/wpa_supplicant_8` `WPA_SUPPLICANT_VERSION := VER_0_8_X`.
8. Rebase/verify all 6 patches in `patches/` and `libshims/` against Android 9 APIs.
9. Compile `sepolicy/` against Pie `system/sepolicy` (`28.0`) and check `/system` size vs `1,200 MiB`.
