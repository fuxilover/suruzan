/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __KSU_SUSFS_V155_BRIDGE_H
#define __KSU_SUSFS_V155_BRIDGE_H

#include <linux/errno.h>
#include <linux/types.h>

#ifdef CONFIG_KSU_SUSFS
void susfs_on_post_fs_data(void);
bool susfs_should_umount_zygote_system_process(void);
void susfs_try_umount_all(uid_t uid);
int ksu_susfs_task_prctl(int option, unsigned long arg2, unsigned long arg3,
			 unsigned long arg4, unsigned long arg5);
int ksu_susfs_handle_reboot_cmd(unsigned int cmd, void __user **arg);
bool susfs_is_current_ksu_domain(void);
bool susfs_is_current_zygote_domain(void);
bool susfs_is_current_init_domain(void);
bool susfs_is_allow_su(void);
void ksu_try_umount(const char *mnt, bool check_mnt, int flags, uid_t uid);
#else
static inline void susfs_on_post_fs_data(void) {}
static inline bool susfs_should_umount_zygote_system_process(void)
{
	return false;
}
static inline void susfs_try_umount_all(uid_t uid) {}
static inline int ksu_susfs_task_prctl(int option, unsigned long arg2,
				       unsigned long arg3, unsigned long arg4,
				       unsigned long arg5)
{
	return -ENOSYS;
}
static inline int ksu_susfs_handle_reboot_cmd(unsigned int cmd,
					      void __user **arg)
{
	return 0;
}
#endif

#endif /* __KSU_SUSFS_V155_BRIDGE_H */
