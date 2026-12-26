# Suruzan Kernel v2.0 — POCO F3 / Redmi K40 (`alioth`, HyperOS / Android 17)

Standalone SM8250 HyperOS kernel rebased onto the Android 17-compatible BPF backport base (`lineage-mocca-stock-freq`, legacy `liyafe1997` base archived on branch `v1-legacy-liyafe1997`).

## Key Features
- **Linux `4.19.325-Suruzan-v2.0`** (`Suruzan GCC 17`, Eva GCC 17 `20261115`)
- **Android 17 / HyperOS OS4.0 BPF backport:** `CONFIG_BPF_LSM=y`, `CONFIG_FUSE_BPF=y`, `CONFIG_NET_ACT_BPF=y`, `CONFIG_LSM="...,bpf"`, `ringbuf`, `trampoline`, `bpf_iter`, `bpf_struct_ops`, `sysfs_btf`
- **Stock SM8250-AC CPU frequencies (`no eff`)** + GPU `670–150 MHz` undervolt + `58 ms` idle timeout
- **Root, VFS & Hiding:**
  - **SukiSU-Ultra v3.1.7** (`f4863b20`, `CONFIG_KSU_MANUAL_HOOK=y`, `CONFIG_KSU_MULTI_MANAGER_SUPPORT=y`, `CONFIG_KPM=y`)
  - **SUSFS v1.5.5** (`simonpunk/susfs4ksu` `kernel-4.19`, `CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT=y`)
  - **NoMount v2.3.1** (`CONFIG_NOMOUNT=y`)
- **Custom `CONFIG_SURUZAN_CORE` sysfs (`/sys/kernel/suruzan/`):**
  - `version`, `features`, `wl_enabled`, `wl_blocklist`, `wl_blocked_count`, `fsync_enabled`
- **HyperOS & I/O Tuning:** `CONFIG_RTMM=y`, `CONFIG_ZRAM_WRITEBACK=y`, `CONFIG_HZ_300=y`, `CONFIG_DEFAULT_BBR=y`, `CONFIG_EROFS_FS=y`, `CONFIG_EROFS_FS_PCPU_KTHREAD_HIPRI=y`, `CONFIG_F2FS_FS_COMPRESSION=y`, `CONFIG_TASK_DELAY_ACCT=y`, `CONFIG_USB_SERIAL_CH341=y`, `CONFIG_USB_SERIAL_PL2303=y`
- **Fixed AnyKernel3 packaging:** updates `boot`, `dtbo`, and `vendor_boot` (`dtb`).

## Manager
- **SukiSU-Ultra Manager** + SUSFS module for `v1.5.5`.