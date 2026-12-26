// SPDX-License-Identifier: GPL-2.0
/*
 * Suruzan Kernel core sysfs interface, wakelock blocker, and fsync toggle.
 */

#include <linux/atomic.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/suruzan.h>
#include <linux/sysfs.h>

#define SURUZAN_WL_BUF_SIZE 1024

static struct kobject *suruzan_kobj;

static bool suruzan_wl_enabled;
static bool suruzan_fsync_enabled = true;
static atomic64_t suruzan_wl_blocked_cnt = ATOMIC64_INIT(0);

static DEFINE_RWLOCK(suruzan_wl_lock);
static char suruzan_wl_buf[SURUZAN_WL_BUF_SIZE];
static size_t suruzan_wl_len;

static bool suruzan_is_delim(char c)
{
	return c == ';' || c == ',' || c == '\n' || c == '\r' ||
	       c == ' ' || c == '\t';
}

bool suruzan_is_wakelock_blocked(const char *name)
{
	unsigned long flags;
	size_t name_len;
	const char *p;
	const char *end;
	bool blocked = false;

	if (!READ_ONCE(suruzan_wl_enabled) || !name || !*name)
		return false;

	name_len = strlen(name);
	read_lock_irqsave(&suruzan_wl_lock, flags);
	p = suruzan_wl_buf;
	end = suruzan_wl_buf + suruzan_wl_len;

	while (p < end) {
		const char *q;

		while (p < end && suruzan_is_delim(*p))
			p++;
		if (p >= end)
			break;
		q = p;
		while (q < end && !suruzan_is_delim(*q))
			q++;
		if ((size_t)(q - p) == name_len && !memcmp(p, name, name_len)) {
			blocked = true;
			break;
		}
		p = q;
	}
	read_unlock_irqrestore(&suruzan_wl_lock, flags);

	if (blocked)
		atomic64_inc(&suruzan_wl_blocked_cnt);

	return blocked;
}
EXPORT_SYMBOL_GPL(suruzan_is_wakelock_blocked);

bool suruzan_fsync_is_enabled(void)
{
	return READ_ONCE(suruzan_fsync_enabled);
}
EXPORT_SYMBOL_GPL(suruzan_fsync_is_enabled);

static ssize_t suruzan_version_show(struct kobject *kobj,
				    struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%s\n", SURUZAN_VERSION_STR);
}

static ssize_t suruzan_features_show(struct kobject *kobj,
				     struct kobj_attribute *attr, char *buf)
{
	ssize_t pos = 0;

	pos += scnprintf(buf + pos, PAGE_SIZE - pos,
			 "stock_sm8250ac_freq gpu_uv_670_150 gpu_idle_58ms ");
#ifdef CONFIG_BPF_LSM
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "bpf_a17 ");
#endif
#ifdef CONFIG_RTMM
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "rtmm ");
#endif
#ifdef CONFIG_EROFS_FS_PCPU_KTHREAD_HIPRI
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "erofs_pcpu_hipri ");
#endif
#ifdef CONFIG_F2FS_FS_COMPRESSION
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "f2fs_compression ");
#endif
#ifdef CONFIG_ZRAM_WRITEBACK
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "zram_wb ");
#endif
#ifdef CONFIG_DEFAULT_BBR
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "tcp_bbr ");
#endif
#ifdef CONFIG_HZ_300
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "hz_300 ");
#endif
#ifdef CONFIG_NOMOUNT
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "nomount ");
#endif
#ifdef CONFIG_KSU
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "resukisu_uapi6 ");
#endif
#ifdef CONFIG_KSU_SUSFS
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "susfs_155 ");
#endif
	pos += scnprintf(buf + pos, PAGE_SIZE - pos, "wl_blocker fsync_toggle\n");

	return pos;
}

static ssize_t suruzan_wl_enabled_show(struct kobject *kobj,
				       struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%d\n",
			 READ_ONCE(suruzan_wl_enabled) ? 1 : 0);
}

static ssize_t suruzan_wl_enabled_store(struct kobject *kobj,
					struct kobj_attribute *attr,
					const char *buf, size_t count)
{
	bool val;
	int ret;

	ret = kstrtobool(buf, &val);
	if (ret)
		return ret;

	WRITE_ONCE(suruzan_wl_enabled, val);
	return count;
}

static ssize_t suruzan_wl_blocklist_show(struct kobject *kobj,
					 struct kobj_attribute *attr, char *buf)
{
	unsigned long flags;
	ssize_t ret;

	read_lock_irqsave(&suruzan_wl_lock, flags);
	ret = scnprintf(buf, PAGE_SIZE, "%s\n", suruzan_wl_buf);
	read_unlock_irqrestore(&suruzan_wl_lock, flags);

	return ret;
}

static ssize_t suruzan_wl_blocklist_store(struct kobject *kobj,
					  struct kobj_attribute *attr,
					  const char *buf, size_t count)
{
	unsigned long flags;
	size_t len;

	len = min_t(size_t, count, SURUZAN_WL_BUF_SIZE - 1);
	while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		len--;

	write_lock_irqsave(&suruzan_wl_lock, flags);
	memcpy(suruzan_wl_buf, buf, len);
	suruzan_wl_buf[len] = '\0';
	suruzan_wl_len = len;
	write_unlock_irqrestore(&suruzan_wl_lock, flags);

	return count;
}

static ssize_t suruzan_wl_blocked_count_show(struct kobject *kobj,
					     struct kobj_attribute *attr,
					     char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%lld\n",
			 (long long)atomic64_read(&suruzan_wl_blocked_cnt));
}

static ssize_t suruzan_fsync_enabled_show(struct kobject *kobj,
					  struct kobj_attribute *attr,
					  char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%d\n",
			 READ_ONCE(suruzan_fsync_enabled) ? 1 : 0);
}

static ssize_t suruzan_fsync_enabled_store(struct kobject *kobj,
					   struct kobj_attribute *attr,
					   const char *buf, size_t count)
{
	bool val;
	int ret;

	ret = kstrtobool(buf, &val);
	if (ret)
		return ret;

	WRITE_ONCE(suruzan_fsync_enabled, val);
	return count;
}

static struct kobj_attribute suruzan_version_attr =
	__ATTR(version, 0444, suruzan_version_show, NULL);
static struct kobj_attribute suruzan_features_attr =
	__ATTR(features, 0444, suruzan_features_show, NULL);
static struct kobj_attribute suruzan_wl_enabled_attr =
	__ATTR(wl_enabled, 0644, suruzan_wl_enabled_show,
	       suruzan_wl_enabled_store);
static struct kobj_attribute suruzan_wl_blocklist_attr =
	__ATTR(wl_blocklist, 0644, suruzan_wl_blocklist_show,
	       suruzan_wl_blocklist_store);
static struct kobj_attribute suruzan_wl_blocked_count_attr =
	__ATTR(wl_blocked_count, 0444, suruzan_wl_blocked_count_show, NULL);
static struct kobj_attribute suruzan_fsync_enabled_attr =
	__ATTR(fsync_enabled, 0644, suruzan_fsync_enabled_show,
	       suruzan_fsync_enabled_store);

static struct attribute *suruzan_attrs[] = {
	&suruzan_version_attr.attr,
	&suruzan_features_attr.attr,
	&suruzan_wl_enabled_attr.attr,
	&suruzan_wl_blocklist_attr.attr,
	&suruzan_wl_blocked_count_attr.attr,
	&suruzan_fsync_enabled_attr.attr,
	NULL,
};

static const struct attribute_group suruzan_attr_group = {
	.attrs = suruzan_attrs,
};

static int __init suruzan_core_init(void)
{
	int ret;

	suruzan_kobj = kobject_create_and_add("suruzan", kernel_kobj);
	if (!suruzan_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(suruzan_kobj, &suruzan_attr_group);
	if (ret) {
		kobject_put(suruzan_kobj);
		suruzan_kobj = NULL;
		pr_err("suruzan: failed to create sysfs group: %d\n", ret);
		return ret;
	}

	pr_info("suruzan: %s initialized\n", SURUZAN_VERSION_STR);
	return 0;
}
late_initcall(suruzan_core_init);
