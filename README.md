# Suruzan Kernel v2.1.2 — POCO F3 / Redmi K40 (`alioth`, HyperOS / Android 17)

Standalone SM8250 HyperOS kernel with Android 17 BPF backport, **ReSukiSU (`uapi: 6`)** multi-manager support, and official **SUSFS v1.5.5** (`simonpunk/susfs4ksu` `kernel-4.19`).

## Key Features
- **Linux `4.19.325-Suruzan-v2.1.2`** (`Suruzan GCC 17`, Eva GCC 17 `20261115`)
- **Android 17 / HyperOS OS4.0 BPF backport:** `CONFIG_BPF_LSM=y`, `CONFIG_FUSE_BPF=y`, `CONFIG_NET_ACT_BPF=y`, `CONFIG_LSM="...,bpf"`, `ringbuf`, `trampoline`, `bpf_iter`, `bpf_struct_ops`, `sysfs_btf`
- **Stock SM8250-AC CPU frequencies (`no eff`)** + GPU `670–150 MHz` undervolt + `58 ms` idle timeout
- **Root, VFS & Hiding:**
  - **ReSukiSU (`uapi: 6`, `35353`, `591cb528`)** with `CONFIG_KSU_MANUAL_HOOK=y` & `CONFIG_KSU_MULTI_MANAGER_SUPPORT=y` — works with **KernelSU Official v3.x**, **KowSU v3.3.0**, **ReSukiSU / BakaSU**, and dynamic managers
  - **Official SUSFS v1.5.5** (`simonpunk/susfs4ksu` `kernel-4.19`, pure `prctl` ABI with `u64` feature bitmask + `ksu_cred` umount for `sidex15`'s universal `ksu_susfs` binary / `ksu_module_susfs_1.5.2+`; **NO v2.4.0**)
  - **NoMount v2.3.1** (`CONFIG_NOMOUNT=y`)
- **Custom `CONFIG_SURUZAN_CORE` sysfs (`/sys/kernel/suruzan/`):** `version`, `features`, `wl_enabled`, `wl_blocklist`, `wl_blocked_count`, `fsync_enabled`
- **HyperOS & I/O Tuning:** `CONFIG_RTMM=y`, `CONFIG_ZRAM_WRITEBACK=y`, `CONFIG_HZ_300=y`, `CONFIG_DEFAULT_BBR=y`, `CONFIG_EROFS_FS=y`, `CONFIG_EROFS_FS_PCPU_KTHREAD_HIPRI=y`, `CONFIG_F2FS_FS_COMPRESSION=y`, `CONFIG_TASK_DELAY_ACCT=y`, `CONFIG_USB_SERIAL_CH341=y`, `CONFIG_USB_SERIAL_PL2303=y`
- **Fixed AnyKernel3 packaging:** updates `boot`, `dtbo`, and `vendor_boot` (`dtb`).
- **5000 mAh (`5k` / BM53) battery support:** includes both stock 4520 mAh and 5000 mAh `dtbo.img` profiles. Flash the `-5k-*.zip` archive directly for a 5000 mAh modded battery, or the standard archive for stock 4520 mAh (renaming the standard archive to include `5k` in the filename also enables the 5000 mAh profile automatically).

## Supported Managers
- **KowSU v3.3.0+**, **KernelSU Official v3.x**, **ReSukiSU / BakaSU** (`uapi: 6`) + SUSFS module for **`v1.5.5`**.