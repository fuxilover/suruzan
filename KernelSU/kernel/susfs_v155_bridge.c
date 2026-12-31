// SPDX-License-Identifier: GPL-2.0
/*
 * Bridge between ReSukiSU (supercall/uapi6-7, manual hook mode) and official
 * simonpunk/susfs4ksu kernel-4.19 (SUSFS v1.5.5).
 */

#ifdef CONFIG_KSU_SUSFS

#include <linux/cred.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/mount.h>
#include <linux/namei.h>
#include <linux/path.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/stat.h>
#include <linux/string.h>
#include <linux/susfs.h>
#include <linux/susfs_def.h>
#include <linux/uaccess.h>
#include <linux/uidgid.h>
#include <linux/version.h>

#include "compat/kernel_compat.h"
#include "feature/kernel_umount.h"
#include "ksu.h"
#include "policy/allowlist.h"
#include "selinux/selinux.h"
#include "susfs_v155_bridge.h"

#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
extern bool susfs_is_log_enabled __read_mostly;
#endif

extern bool susfs_is_mnt_devname_ksu(struct path *path);

#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
static bool susfs_is_umount_for_zygote_system_process_enabled;
#endif

#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
extern void susfs_run_try_umount_for_current_mnt_ns(void);
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
extern bool susfs_is_auto_add_sus_bind_mount_enabled;
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
extern bool susfs_is_auto_add_sus_ksu_default_mount_enabled;
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
extern bool susfs_is_auto_add_try_umount_for_bind_mount_enabled;
#endif

bool susfs_should_umount_zygote_system_process(void)
{
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	return susfs_is_umount_for_zygote_system_process_enabled;
#else
	return false;
#endif
}

bool susfs_is_current_ksu_domain(void)
{
	return is_ksu_domain();
}

bool susfs_is_current_zygote_domain(void)
{
	return is_zygote(current_cred());
}

bool susfs_is_current_init_domain(void)
{
	return is_init(current_cred());
}

bool susfs_is_allow_su(void)
{
	return is_ksu_domain() ||
	       ksu_is_allow_uid_for_current(ksu_get_uid_t(current_uid()));
}

void ksu_try_umount(const char *mnt, bool check_mnt, int flags, uid_t uid)
{
	struct path path;
	const struct cred *saved = ksu_cred ? override_creds(ksu_cred) : NULL;

	if (check_mnt) {
		if (kern_path(mnt, 0, &path))
			goto out_revert;
		if (!susfs_is_mnt_devname_ksu(&path)) {
			path_put(&path);
			goto out_revert;
		}
		path_put(&path);
	}

#if defined(CONFIG_KSU_SUSFS_TRY_UMOUNT) && defined(CONFIG_KSU_SUSFS_ENABLE_LOG)
	if (susfs_is_log_enabled)
		pr_info("susfs: umounting '%s' for uid: %d\n", mnt, uid);
#endif
	try_umount(mnt, flags);

out_revert:
	if (saved)
		revert_creds(saved);
}

void susfs_try_umount_all(uid_t uid)
{
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	susfs_try_umount(uid);
	ksu_try_umount("/system", true, 0, uid);
	ksu_try_umount("/system_ext", true, 0, uid);
	ksu_try_umount("/vendor", true, 0, uid);
	ksu_try_umount("/product", true, 0, uid);
	ksu_try_umount("/odm", true, 0, uid);
	ksu_try_umount("/data/adb/modules", false, MNT_DETACH, uid);
	ksu_try_umount("/debug_ramdisk", true, MNT_DETACH, uid);
#endif
}

void susfs_on_post_fs_data(void)
{
	struct path path;

#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	if (!kern_path(DATA_ADB_UMOUNT_FOR_ZYGOTE_SYSTEM_PROCESS, 0, &path)) {
		susfs_is_umount_for_zygote_system_process_enabled = true;
		path_put(&path);
	}
	pr_info("susfs_is_umount_for_zygote_system_process_enabled: %d\n",
		susfs_is_umount_for_zygote_system_process_enabled);
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
	if (!kern_path(DATA_ADB_NO_AUTO_ADD_SUS_BIND_MOUNT, 0, &path)) {
		susfs_is_auto_add_sus_bind_mount_enabled = false;
		path_put(&path);
	}
	pr_info("susfs_is_auto_add_sus_bind_mount_enabled: %d\n",
		susfs_is_auto_add_sus_bind_mount_enabled);
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
	if (!kern_path(DATA_ADB_NO_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT, 0, &path)) {
		susfs_is_auto_add_sus_ksu_default_mount_enabled = false;
		path_put(&path);
	}
	pr_info("susfs_is_auto_add_sus_ksu_default_mount_enabled: %d\n",
		susfs_is_auto_add_sus_ksu_default_mount_enabled);
#endif

#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
	if (!kern_path(DATA_ADB_NO_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT, 0, &path)) {
		susfs_is_auto_add_try_umount_for_bind_mount_enabled = false;
		path_put(&path);
	}
	pr_info("susfs_is_auto_add_try_umount_for_bind_mount_enabled: %d\n",
		susfs_is_auto_add_try_umount_for_bind_mount_enabled);
#endif
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
#define susfs_write_ok(addr, size) access_ok(addr, size)
#else
#define susfs_write_ok(addr, size) access_ok(VERIFY_WRITE, addr, size)
#endif

static int susfs_append_feature(char *buf, size_t buf_size, size_t *pos,
				const char *line)
{
	size_t len = strlen(line);

	if (*pos + len >= buf_size)
		return -ENOMEM;
	memcpy(buf + *pos, line, len);
	*pos += len;
	return 0;
}

static int susfs_fill_enabled_features(char *buf, size_t buf_size)
{
	size_t pos = 0;

#ifdef CONFIG_KSU_SUSFS_SUS_PATH
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SUS_PATH\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SUS_MOUNT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SUS_KSTAT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_OVERLAYFS
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SUS_OVERLAYFS\n");
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_TRY_UMOUNT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SPOOF_UNAME\n");
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_ENABLE_LOG\n");
#endif
#ifdef CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG\n");
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_OPEN_REDIRECT\n");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_SU
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_SUS_SU\n");
#endif
#ifdef CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT
	susfs_append_feature(buf, buf_size, &pos, "CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT\n");
#endif
	buf[pos] = '\0';
	return 0;
}

static u64 susfs_get_enabled_features_bitmask(void)
{
	u64 enabled_features = 0;

#ifdef CONFIG_KSU_SUSFS_SUS_PATH
	enabled_features |= (1ULL << 0);
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	enabled_features |= (1ULL << 1);
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
	enabled_features |= (1ULL << 2);
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
	enabled_features |= (1ULL << 3);
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	enabled_features |= (1ULL << 4);
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_OVERLAYFS
	enabled_features |= (1ULL << 5);
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	enabled_features |= (1ULL << 6);
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
	enabled_features |= (1ULL << 7);
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
	enabled_features |= (1ULL << 8);
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
	enabled_features |= (1ULL << 9);
#endif
#ifdef CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS
	enabled_features |= (1ULL << 10);
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	enabled_features |= (1ULL << 11);
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
	enabled_features |= (1ULL << 12);
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_SU
	enabled_features |= (1ULL << 13);
#endif
#ifdef CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT
	enabled_features |= (1ULL << 14);
#endif
	return enabled_features;
}

int ksu_susfs_task_prctl(int option, unsigned long arg2, unsigned long arg3,
			 unsigned long arg4, unsigned long arg5)
{
	int error = 0;

	if (option != KERNEL_SU_OPTION)
		return -ENOSYS;
	if (ksu_get_uid_t(current_uid()) != 0)
		return -ENOSYS;

	switch (arg2) {
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
	case CMD_SUSFS_ADD_SUS_PATH:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_sus_path)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_sus_path((struct st_susfs_sus_path __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_SUS_PATH -> ret: %d\n", error);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	case CMD_SUSFS_ADD_SUS_MOUNT:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_sus_mount)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_sus_mount((struct st_susfs_sus_mount __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_SUS_MOUNT -> ret: %d\n", error);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	case CMD_SUSFS_ADD_SUS_KSTAT:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_sus_kstat)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_sus_kstat((struct st_susfs_sus_kstat __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_SUS_KSTAT -> ret: %d\n", error);
		break;
	case CMD_SUSFS_UPDATE_SUS_KSTAT:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_sus_kstat)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_update_sus_kstat((struct st_susfs_sus_kstat __user *)arg3);
		pr_info("susfs: CMD_SUSFS_UPDATE_SUS_KSTAT -> ret: %d\n", error);
		break;
	case CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_sus_kstat)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_sus_kstat((struct st_susfs_sus_kstat __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY -> ret: %d\n", error);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	case CMD_SUSFS_ADD_TRY_UMOUNT:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_try_umount)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_try_umount((struct st_susfs_try_umount __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_TRY_UMOUNT -> ret: %d\n", error);
		break;
	case CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS:
		susfs_run_try_umount_for_current_mnt_ns();
		pr_info("susfs: CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS -> ret: %d\n", error);
		if (arg5 != 0 && susfs_write_ok((void __user *)arg5, sizeof(error))) {
			if (copy_to_user((void __user *)arg5, &error, sizeof(error)))
				pr_info("susfs: copy_to_user(arg5) failed\n");
		}
		return -ENOSYS;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
	case CMD_SUSFS_SET_UNAME:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_uname)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_set_uname((struct st_susfs_uname __user *)arg3);
		pr_info("susfs: CMD_SUSFS_SET_UNAME -> ret: %d\n", error);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
	case CMD_SUSFS_ENABLE_LOG:
		if (!susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		if (arg3 != 0 && arg3 != 1)
			error = -EINVAL;
		else
			susfs_set_log(arg3);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	case CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG:
		if (!ksu_access_ok((void __user *)arg3, SUSFS_FAKE_CMDLINE_OR_BOOTCONFIG_SIZE) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_set_cmdline_or_bootconfig((char __user *)arg3);
		pr_info("susfs: CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG -> ret: %d\n", error);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
	case CMD_SUSFS_ADD_OPEN_REDIRECT:
		if (!ksu_access_ok((void __user *)arg3, sizeof(struct st_susfs_open_redirect)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = susfs_add_open_redirect((struct st_susfs_open_redirect __user *)arg3);
		pr_info("susfs: CMD_SUSFS_ADD_OPEN_REDIRECT -> ret: %d\n", error);
		break;
#endif
	case CMD_SUSFS_SHOW_VERSION: {
		int len = strlen(SUSFS_VERSION) + 1;

		if (!susfs_write_ok((void __user *)arg3, len) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = copy_to_user((void __user *)arg3, SUSFS_VERSION, len);
		pr_info("susfs: CMD_SUSFS_SHOW_VERSION -> ret: %d\n", error);
		break;
	}
	case CMD_SUSFS_SHOW_VARIANT: {
		int len = strlen(SUSFS_VARIANT) + 1;

		if (!susfs_write_ok((void __user *)arg3, len) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = copy_to_user((void __user *)arg3, SUSFS_VARIANT, len);
		pr_info("susfs: CMD_SUSFS_SHOW_VARIANT -> ret: %d\n", error);
		break;
	}
	case CMD_SUSFS_SHOW_ENABLED_FEATURES: {
		if (arg4 == 0) {
			u64 enabled_features = susfs_get_enabled_features_bitmask();

			if (!susfs_write_ok((void __user *)arg3, sizeof(u64)) ||
			    !susfs_write_ok((void __user *)arg5, sizeof(error)))
				return -ENOSYS;
			error = copy_to_user((void __user *)arg3, &enabled_features,
					     sizeof(enabled_features));
			pr_info("susfs: CMD_SUSFS_SHOW_ENABLED_FEATURES (u64) -> ret: %d\n",
				error);
		} else {
			char *buf;

			if (arg4 > PAGE_SIZE ||
			    !susfs_write_ok((void __user *)arg3, arg4) ||
			    !susfs_write_ok((void __user *)arg5, sizeof(error)))
				return -ENOSYS;
			buf = kzalloc(arg4, GFP_KERNEL);
			if (!buf)
				return -ENOMEM;
			susfs_fill_enabled_features(buf, arg4);
			error = copy_to_user((void __user *)arg3, buf, arg4);
			kfree(buf);
			pr_info("susfs: CMD_SUSFS_SHOW_ENABLED_FEATURES (buf) -> ret: %d\n",
				error);
		}
		break;
	}
	case CMD_SUSFS_SHOW_SUS_SU_WORKING_MODE: {
		int mode = SUS_SU_DISABLED;

		if (!susfs_write_ok((void __user *)arg3, sizeof(mode)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = copy_to_user((void __user *)arg3, &mode, sizeof(mode));
		break;
	}
	case CMD_SUSFS_IS_SUS_SU_READY: {
		bool ready = false;

		if (!susfs_write_ok((void __user *)arg3, sizeof(ready)) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		error = copy_to_user((void __user *)arg3, &ready, sizeof(ready));
		break;
	}
	default:
		return -ENOSYS;
	}

	if (copy_to_user((void __user *)arg5, &error, sizeof(error)))
		pr_info("susfs: copy_to_user(arg5) failed\n");

	return -ENOSYS;
}

/*
 * Read-only SUSFS_MAGIC (0xFAFAFAFA) reboot query structs for modern managers
 * (KowSU v3.3.0+, ReSukiSU / BakaSU) so they correctly report SUSFS v1.5.5.
 */
struct susfs_reboot_version {
	char susfs_version[16];
	int err;
};

struct susfs_reboot_variant {
	char susfs_variant[16];
	int err;
};

struct susfs_reboot_enabled_features {
	char enabled_features[8192];
	int err;
};

int ksu_susfs_handle_reboot_cmd(unsigned int cmd, void __user **arg)
{
	if (!arg || !*arg)
		return 0;

	switch (cmd) {
	case CMD_SUSFS_SHOW_VERSION: {
		struct susfs_reboot_version info = { 0 };

		if (copy_from_user(&info, *arg, sizeof(info))) {
			info.err = -EFAULT;
		} else {
			strscpy(info.susfs_version, SUSFS_VERSION,
				sizeof(info.susfs_version) - 1);
			info.err = 0;
		}
		if (copy_to_user(*arg, &info, sizeof(info)))
			pr_info("susfs: reboot CMD_SUSFS_SHOW_VERSION copy_to_user failed\n");
		break;
	}
	case CMD_SUSFS_SHOW_VARIANT: {
		struct susfs_reboot_variant info = { 0 };

		if (copy_from_user(&info, *arg, sizeof(info))) {
			info.err = -EFAULT;
		} else {
			strscpy(info.susfs_variant, SUSFS_VARIANT,
				sizeof(info.susfs_variant) - 1);
			info.err = 0;
		}
		if (copy_to_user(*arg, &info, sizeof(info)))
			pr_info("susfs: reboot CMD_SUSFS_SHOW_VARIANT copy_to_user failed\n");
		break;
	}
	case CMD_SUSFS_SHOW_ENABLED_FEATURES: {
		struct susfs_reboot_enabled_features *info;

		info = kzalloc(sizeof(*info), GFP_KERNEL);
		if (!info)
			return 0;
		if (copy_from_user(info, *arg, sizeof(*info))) {
			info->err = -EFAULT;
		} else {
			susfs_fill_enabled_features(info->enabled_features,
						    sizeof(info->enabled_features));
			info->err = 0;
		}
		if (copy_to_user(*arg, info, sizeof(*info)))
			pr_info("susfs: reboot CMD_SUSFS_SHOW_ENABLED_FEATURES copy_to_user failed\n");
		kfree(info);
		break;
	}
	default:
		break;
	}

	return 0;
}

#endif /* CONFIG_KSU_SUSFS */
