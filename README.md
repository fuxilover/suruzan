# Suruzan Kernel (`alioth` — HyperOS / MIUI)

Standalone Linux `4.19.325` kernel for **POCO F3 / Redmi K40 / Mi 11X (`alioth`)** tailored for **HyperOS / MIUI**, built on [`liyafe1997/kernel_xiaomi_sm8250_mod`](https://github.com/liyafe1997/kernel_xiaomi_sm8250_mod) (`android15-lineage22-mod`).

## Key Features
- **HyperOS / MIUI native subsystems:** `XIAOMI_MIUI`, `MILLET`, `MIGT` + `MIGT_ENERGY_MODEL`, `PERF_HUMANTASK`, `PERF_CRITICAL_RT_TASK`, `SF_BINDER`, `BINDER_OPT`, `MI_RECLAIM`, `RTMM`, `BOOTUP_RECLAIM`, `MI_FRAGMENTION`, `MIUI_ZRAM_MEMORY_TRACKING`, `STATIC_USERMODEHELPER_PATH="/system/bin/micd"`, and MIUI/HyperOS display DTS patches (smart-fps, panel dimensions, brightness control).
- **1% battery stuck fix:** PM8150 Fuel Gauge GEN4 fix for `alioth`.
- **Stock SM8250-AC frequencies:** Full stock CPU & GPU frequencies and voltages without underclocking (`effcpu` not applied) and without deep-sleep freeze issues.
- **Storage, memory & network:** `EROFS`, `F2FS` compression + realtime discard, `ZRAM` (`ZSTD` default + writeback), `TCP BBR` (`CONFIG_DEFAULT_BBR=y`), `CONFIG_HZ_300=y`, USB-Serial, CANBus.
- **Root & hiding:** **SukiSU-Ultra** (`KPM 0.12.0` patched `Image`) + **SUSFS v1.5.7** (`CONFIG_KALLSYMS_ALL=y`).

## Usage Notes
- Flash the AnyKernel3 `.zip` from [Releases](https://github.com/fuxilover/suruzan/releases) in TWRP/OrangeFox or Kernel Flasher.
- `dtbo.img` is intentionally not included/flashed to avoid the lockscreen max-brightness bug on `alioth`.
- Recommended manager: **SukiSU Manager v3.2.0** (v4.0+ is not compatible with this KPM 0.12.0 kernel branch) + [`susfs4ksu-module`](https://github.com/sidex15/susfs4ksu-module/releases).

## Credits
- [`liyafe1997/kernel_xiaomi_sm8250_mod`](https://github.com/liyafe1997/kernel_xiaomi_sm8250_mod)
- [`UtsavBalar1231/kernel_xiaomi_sm8250`](https://github.com/UtsavBalar1231/kernel_xiaomi_sm8250)
- [`ShirkNeko/SukiSU-Ultra`](https://github.com/ShirkNeko/SukiSU-Ultra) & [`simonpunk/susfs4ksu`](https://gitlab.com/simonpunk/susfs4ksu)
- [`ZyCromerZ/Clang`](https://github.com/ZyCromerZ/Clang)
