/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SURUZAN_H
#define _LINUX_SURUZAN_H

#include <linux/types.h>

#define SURUZAN_VERSION_STR "Suruzan v1.0.1 (4.19.325-alioth-hyperos)"

#ifdef CONFIG_SURUZAN_CORE
bool suruzan_is_wakelock_blocked(const char *name);
bool suruzan_fsync_is_enabled(void);
#else
static inline bool suruzan_is_wakelock_blocked(const char *name)
{
	return false;
}

static inline bool suruzan_fsync_is_enabled(void)
{
	return true;
}
#endif

#endif /* _LINUX_SURUZAN_H */
