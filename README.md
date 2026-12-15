# Suruzan Kernel v1.0 (`alioth` — HyperOS / MIUI)

Standalone Linux `4.19.325` kernel (`4.19.325-Suruzan-v1.0`) for **POCO F3 / Redmi K40 / Mi 11X (`alioth`)** engineered for **HyperOS / MIUI**.

## Suruzan Custom Features
- **System identity & HyperOS version display fix:** Reports `4.19.325-Suruzan-v1.0` (`Suruzan Clang 16.0.6`) cleanly in HyperOS Settings → About phone (avoids MIUI's `/proc/version` parser parentheses bug).
- **Custom kernel module (`CONFIG_SURUZAN_CORE`):** Exposes `/sys/kernel/suruzan/` (`version`, `features`, `wl_enabled`, `wl_blocklist`, `wl_blocked_count`, `fsync_enabled`) with an IRQ-safe runtime wakelock blocker (`wakeup_source_activate`) and dynamic fsync toggle (`vfs_fsync_range`), both in safe default state out of the box (`wl_enabled=0`, `fsync_enabled=1`).
- **NoMount v2.3.1 (`CONFIG_NOMOUNT`):** Built-in VFS path mounting subsystem.
- **EROFS & I/O tuning:** High-priority per-CPU async decompression kthreads (`CONFIG_EROFS_FS_PCPU_KTHREAD=y`, `CONFIG_EROFS_FS_PCPU_KTHREAD_HIPRI=y`), `F2FS` compression + realtime discard, `ZRAM` (`ZSTD` default + writeback).
- **Adreno 650 GPU tuning:** Reduced idle timeout (`80 ms` → `58 ms`) in `kona-gpu.dtsi` with full stock SM8250-AC CPU & GPU frequencies and voltages (no underclocking).
- **Network & scheduling:** `CONFIG_HZ_300=y`, `TCP BBR` (`CONFIG_DEFAULT_BBR=y`) + `Westwood`.
- **HyperOS / MIUI native subsystems:** `XIAOMI_MIUI`, `MILLET`, `MIGT` + `MIGT_ENERGY_MODEL`, `PERF_HUMANTASK`, `PERF_CRITICAL_RT_TASK`, `SF_BINDER`, `BINDER_OPT`, `MI_RECLAIM`, `RTMM`, `BOOTUP_RECLAIM`, `MI_FRAGMENTION`, `MIUI_ZRAM_MEMORY_TRACKING`, `STATIC_USERMODEHELPER_PATH="/system/bin/micd"`, MIUI/HyperOS display DTS patches (`k11a` dimensions, smart-fps, brightness), and PM8150 1% battery fix.
- **Root & hiding:** **SukiSU-Ultra** (`KPM 0.12.0` patched `Image`) + **SUSFS v1.5.7** (`CONFIG_KALLSYMS_ALL=y`).

## Usage Notes
- Flash the AnyKernel3 `.zip` from [Releases](https://github.com/fuxilover/suruzan/releases) in TWRP/OrangeFox or Kernel Flasher (`dtbo.img` is intentionally not overwritten).
- Recommended manager: **SukiSU Manager v3.2.0** (v4.0+ is not compatible with KPM 0.12.0) + [`susfs4ksu-module`](https://github.com/sidex15/susfs4ksu-module/releases).
- Runtime sysfs interface:
  - `cat /sys/kernel/suruzan/version`
  - `cat /sys/kernel/suruzan/features`
  - `echo 1 > /sys/kernel/suruzan/wl_enabled` / `echo "qcom_rx_wakelock;wlan_wake" > /sys/kernel/suruzan/wl_blocklist`
  - `echo 0 > /sys/kernel/suruzan/fsync_enabled`

## Credits
- [`liyafe1997/kernel_xiaomi_sm8250_mod`](https://github.com/liyafe1997/kernel_xiaomi_sm8250_mod) · [`UtsavBalar1231/kernel_xiaomi_sm8250`](https://github.com/UtsavBalar1231/kernel_xiaomi_sm8250)
- [`ShirkNeko/SukiSU-Ultra`](https://github.com/ShirkNeko/SukiSU-Ultra) · [`simonpunk/susfs4ksu`](https://gitlab.com/simonpunk/susfs4ksu) · [`ZyCromerZ/Clang`](https://github.com/ZyCromerZ/Clang)
