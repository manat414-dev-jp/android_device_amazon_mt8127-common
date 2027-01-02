# LineageOS 16.0 Source Patches (`mt8127-common`)

These **6 patches** are carried over from the verified **LineageOS 15.1 (v9)** build (`6/6` passed `git apply --check --reverse` on `lineage-15.1`). **They MUST be re-checked and rebased onto `lineage-16.0` (Android 9 / Pie) after `repo sync`.**

## Patch Inventory & Pie (`lineage-16.0`) Rebase Matrix

| Patch File | Target LOS Repo | Modified File(s) | Purpose | LOS 16.0 (Pie) Rebase Notes |
|---|---|---|---|---|
| `bionic_mtk_symbolic_tile_libs.patch` | `bionic` | `linker/linker.cpp` | Sets `has_DT_SYMBOLIC = true` for `libdpframework.so` & `libcamdrv.so` (32-bit only) to prevent 20 colliding `tile_*`/`tpipe_*` symbols (772 B vs 648 B struct mismatch) from hijacking each other's GOT entries (`MDP-0` camera infinite loop). | **Likely needs line-offset rebase.** Pie `bionic/linker/linker.cpp` refactored parts of `soinfo::prelink_image()`. Re-verify `has_DT_SYMBOLIC` flag name & placement and update the comment ("Oreo's" -> "Oreo/Pie's"). |
| `frameworks_base_microg_sigspoof.patch` | `frameworks/base` | `core/res/AndroidManifest.xml`, `core/res/res/values/strings.xml`, `services/core/java/com/android/server/pm/PackageManagerService.java` | Adds user-granted `android.permission.FAKE_PACKAGE_SIGNATURE` (`protectionLevel="dangerous"`) and `mayFakeSignature()` for microG support. | **High chance of rebase needed.** Pie `PackageManagerService.java` heavily refactored signature handling (`SigningDetails` / `generatePackageInfo()`). Verify `PackageParser.Package` signature accessors on `lineage-16.0`. *(Optional — omit if building without signature spoofing.)* |
| `hardware_interfaces_bluetooth_h4_single_write.patch` | `hardware/interfaces` | `bluetooth/1.0/default/h4_protocol.cc` | Coalesces HCI packet type byte + payload into a single `write()` call for MediaTek `/dev/stpbt` packet-oriented BT transport. | **Verify context lines.** Small, self-contained fix; check if `bluetooth/1.0/default/h4_protocol.cc` changed in Pie (still required for MT6627 `/dev/stpbt`). |
| `hardware_interfaces_camera_null_user_guard.patch` | `hardware/interfaces` | `camera/device/1.0/default/CameraDevice.cpp`, `camera/device/1.0/default/CameraDevice_1_0.h` | Adds `sActiveDevice` null-`user` callback guard and `CameraNativeWindowBuffer` (`ptr - 60` fix w/ 7 `static_assert`s) for legacy Fire OS 5.1.1 HAL1 camera blobs. | **Likely needs rebase.** Pie `camera/device/1.0/default/` updated headers/members; re-verify all 7 `static_assert` offsets if `ANativeWindowBuffer` or `buffer_handle_t` changed in Android 9. |
| `hardware_interfaces_gralloc0_skip_fb_free.patch` | `hardware/interfaces` | `graphics/allocator/2.0/default/Gralloc0Allocator.cpp` | Skips `mDevice->free()` on MTK `PRIV_FLAGS_FRAMEBUFFER` (`0x03141592`) handles inside `Gralloc0Allocator::allocate()` so all 3 `FramebufferSurface` slots remain distinct instead of aliasing slot 0. | **Check context lines.** Verify `Gralloc0Allocator.cpp` path/logic in Pie `hardware/interfaces/graphics/allocator/2.0/default/`. |
| `system_bt_tolerate_ext_features_error.patch` | `system/bt` | `hci/src/hci_packet_parser.cc` | Tolerates non-zero status on `Read Local Extended Features` for MT6627 BT controller. | **Check context lines.** Tiny 20-line patch; verify function signature in Pie `system/bt/hci/src/hci_packet_parser.cc`. |

## Additional Pie (16.0) / `Yanny57` Expectations to Watch After Sync
Based on upstream research (`Yanny57` `ford` Android 8.1+ / 18.1 bring-up notes):
- **Audio HAL ABI (`audio@2.0`)**: Android 9 (Pie) added `get_microphones` and changed `audio_hw_device` / `audio_module` flags relative to Oreo 8.1. Test `audio.primary.mt8127.so` carefully; a wrapper or guard may be needed on Pie.
- **HWC / SurfaceFlinger**: Check whether `TARGET_USES_HWC2 := false` (`SurfaceFlinger_hwc1`) still exists in LOS 16.0 `frameworks/native`. If removed, switch to `hwc2on1` (`android.hardware.graphics.composer@2.1`) with legacy MTK framebuffer/blended-layer fixes.
- **ConfigStore**: Oreo used `@1.0-service`; Pie adds `android.hardware.configstore@1.1`. Verify which package LOS 16.0 builds and expects.
- **Kernel `uname` / `memfd_create`**: NOT needed on Android 9 (Pie); `Yanny57` only needed `3.18.0-` `uname` spoofing on Android 10/11 for ART JIT `memfd_create`.
- **Wi-Fi / WMT firmware paths**: Keep non-Treble `/system/etc/firmware/` paths (do not pull `Yanny57`'s `/vendor/odm/firmware/` change unless migrating to full Treble with a dedicated `/vendor` partition).
- **SELinux (`BOARD_SEPOLICY_VERS := 28.0`)**: Expect Pie `system/sepolicy` `neverallow` / attribute updates when compiling `mt8127-common/sepolicy/` for the first time.
- **Sensors HAL (`@1.0`)**: Still disabled pending a `SENSORS_DEVICE_API_VERSION_1_3` wrapper (plus `CLOCK_MONOTONIC` -> `CLOCK_BOOTTIME` timestamp fix if needed).

## How to Apply Patches (Dry-Run First)
Run from the root of your LineageOS 16.0 source tree:

```bash
P=device/amazon/mt8127-common/patches

git -C bionic apply --check "$P/bionic_mtk_symbolic_tile_libs.patch"
git -C bionic apply "$P/bionic_mtk_symbolic_tile_libs.patch"

# Optional: microG signature spoofing (review security trade-off before enabling)
git -C frameworks/base apply --check "$P/frameworks_base_microg_sigspoof.patch"
git -C frameworks/base apply "$P/frameworks_base_microg_sigspoof.patch"

git -C hardware/interfaces apply --check "$P/hardware_interfaces_bluetooth_h4_single_write.patch"
git -C hardware/interfaces apply "$P/hardware_interfaces_bluetooth_h4_single_write.patch"

git -C hardware/interfaces apply --check "$P/hardware_interfaces_camera_null_user_guard.patch"
git -C hardware/interfaces apply "$P/hardware_interfaces_camera_null_user_guard.patch"

git -C hardware/interfaces apply --check "$P/hardware_interfaces_gralloc0_skip_fb_free.patch"
git -C hardware/interfaces apply "$P/hardware_interfaces_gralloc0_skip_fb_free.patch"

git -C system/bt apply --check "$P/system_bt_tolerate_ext_features_error.patch"
git -C system/bt apply "$P/system_bt_tolerate_ext_features_error.patch"
```

> **Signature Spoofing Disclosure**: `frameworks_base_microg_sigspoof.patch` adds `android.permission.FAKE_PACKAGE_SIGNATURE` (`dangerous`, user-granted). Only grant it to trusted apps such as microG; omit this patch if you do not want signature spoofing enabled.
