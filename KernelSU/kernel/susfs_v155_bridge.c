// SPDX-License-Identifier: GPL-2.0
/*
 * Bridge between ReSukiSU (supercall/uapi6, manual hook mode) and official
 * simonpunk/susfs4ksu kernel-4.19 (SUSFS v1.5.5).
 */

#ifdef CONFIG_KSU_SUSFS

#include <linux/cred.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/namei.h>
#include <linux/path.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/susfs.h>
#include <linux/susfs_def.h>
#include <linux/uaccess.h>
#include <linux/uidgid.h>
#include <linux/version.h>

#include "compat/kernel_compat.h"
#include "feature/kernel_umount.h"
#include "policy/allowlist.h"
#include "selinux/selinux.h"
#include "susfs_v155_bridge.h"

#define KERNEL_SU_OPTION 0xDEADBEEF

#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
extern bool susfs_is_log_enabled __read_mostly;
#endif

extern bool susfs_is_mnt_devname_ksu(struct path *path);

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

	if (check_mnt) {
		if (kern_path(mnt, 0, &path))
			return;
		if (!susfs_is_mnt_devname_ksu(&path)) {
			path_put(&path);
			return;
		}
		path_put(&path);
	}

#if defined(CONFIG_KSU_SUSFS_TRY_UMOUNT) && defined(CONFIG_KSU_SUSFS_ENABLE_LOG)
	if (susfs_is_log_enabled)
		pr_info("susfs: umounting '%s' for uid: %d\n", mnt, uid);
#endif
	try_umount(mnt, flags);
}

void susfs_try_umount_all(uid_t uid)
{
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	susfs_try_umount(uid);
#endif
}

void susfs_on_post_fs_data(void)
{
	struct path path;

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
		if (!susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		susfs_run_try_umount_for_current_mnt_ns();
		pr_info("susfs: CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS -> ret: %d\n", error);
		break;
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
		char *buf;

		if (arg4 == 0 || arg4 > PAGE_SIZE ||
		    !susfs_write_ok((void __user *)arg3, arg4) ||
		    !susfs_write_ok((void __user *)arg5, sizeof(error)))
			return -ENOSYS;
		buf = kzalloc(arg4, GFP_KERNEL);
		if (!buf)
			return -ENOMEM;
		susfs_fill_enabled_features(buf, arg4);
		error = copy_to_user((void __user *)arg3, buf, arg4);
		kfree(buf);
		pr_info("susfs: CMD_SUSFS_SHOW_ENABLED_FEATURES -> ret: %d\n", error);
		break;
	}
	default:
		return -ENOSYS;
	}

	if (copy_to_user((void __user *)arg5, &error, sizeof(error)))
		pr_info("susfs: copy_to_user(arg5) failed\n");

	return 0;
}

#endif /* CONFIG_KSU_SUSFS */
