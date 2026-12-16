// SPDX-License-Identifier: GPL-2.0
/* SUSFS v1.5.5 control ABI, adapted to KernelSU Next 3.4.0 / Cronos 3.18. */
#include <linux/cred.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/namei.h>
#include <linux/mutex.h>
#include <linux/susfs.h>
#include <linux/uaccess.h>
#include "selinux/selinux.h"
#include "policy/feature.h"

bool susfs_is_current_ksu_domain(void)
{
	return is_ksu_domain();
}

bool susfs_is_current_zygote_domain(void)
{
	return is_zygote(current_cred());
}

static DEFINE_MUTEX(susfs_control_mutex);

extern void susfs_run_try_umount_for_current_mnt_ns(void);

int ksu_susfs_prctl(int option, unsigned long cmd, unsigned long arg,
		    unsigned long unused, unsigned long result)
{
	void __user *data = (void __user *)arg;
	int error = -EOPNOTSUPP;
	u64 features = 0;

	/* Do not intercept ordinary prctl or another KernelSU command. */
	if ((unsigned int)option != 0xDEADBEEF ||
	    !((cmd >= CMD_SUSFS_ADD_SUS_PATH && cmd <= CMD_SUSFS_IS_SUS_SU_READY) ||
	      cmd == CMD_SUSFS_SUS_SU))
		return -ENOSYS;
	/* A root UID alone must not expose the control path to another domain. */
	if (current_uid().val != 0 || !is_ksu_domain())
		return -EPERM;
	if (!access_ok(VERIFY_WRITE, (void __user *)result, sizeof(error)))
		return -EFAULT;

	mutex_lock(&susfs_control_mutex);
	switch (cmd) {
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
	case CMD_SUSFS_ADD_SUS_PATH:
		error = susfs_add_sus_path(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	case CMD_SUSFS_ADD_SUS_MOUNT:
		error = susfs_add_sus_mount(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	case CMD_SUSFS_ADD_SUS_KSTAT:
		error = susfs_add_sus_kstat(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	case CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY:
		error = susfs_add_sus_kstat(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	case CMD_SUSFS_UPDATE_SUS_KSTAT:
		error = susfs_update_sus_kstat(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	case CMD_SUSFS_ADD_TRY_UMOUNT:
		error = susfs_add_try_umount(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
	case CMD_SUSFS_SET_UNAME:
		error = susfs_set_uname(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	case CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG:
		error = susfs_set_cmdline_or_bootconfig(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
	case CMD_SUSFS_ADD_OPEN_REDIRECT:
		error = susfs_add_open_redirect(data);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
	case CMD_SUSFS_ENABLE_LOG:
		susfs_set_log(arg != 0);
		error = 0;
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	case CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS:
		susfs_run_try_umount_for_current_mnt_ns();
		error = 0;
		break;
#endif
	case CMD_SUSFS_SHOW_VERSION:
		error = copy_to_user(data, SUSFS_VERSION, sizeof(SUSFS_VERSION)) ? -EFAULT : 0;
		break;
	case CMD_SUSFS_SHOW_VARIANT:
		error = copy_to_user(data, SUSFS_VARIANT, sizeof(SUSFS_VARIANT)) ? -EFAULT : 0;
		break;
	case CMD_SUSFS_SHOW_ENABLED_FEATURES:
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
		features |= 1ULL << 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
		features |= 1ULL << 1;
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
		features |= 1ULL << 2;
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
		features |= 1ULL << 3;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
		features |= 1ULL << 4;
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
		features |= 1ULL << 6;
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
		features |= 1ULL << 7;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
		features |= 1ULL << 8;
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
		features |= 1ULL << 9;
#endif
#ifdef CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS
		features |= 1ULL << 10;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
		features |= 1ULL << 11;
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
		features |= 1ULL << 12;
#endif
#ifdef CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT
		features |= 1ULL << 14;
#endif
		error = copy_to_user(data, &features, sizeof(features)) ? -EFAULT : 0;
		break;
	default:
		break;
	}
	mutex_unlock(&susfs_control_mutex);
	return copy_to_user((void __user *)result, &error, sizeof(error)) ? -EFAULT : 0;
}

#include <linux/slab.h>
#include <linux/string.h>

#define SUSFS_ABI_MAX_VERSION_BUFSIZE 16
#define SUSFS_ABI_MAX_VARIANT_BUFSIZE 16
#define SUSFS_ABI_ENABLED_FEATURES_SIZE 8192

struct susfs_abi_version {
	char susfs_version[SUSFS_ABI_MAX_VERSION_BUFSIZE];
	int err;
};

struct susfs_abi_variant {
	char susfs_variant[SUSFS_ABI_MAX_VARIANT_BUFSIZE];
	int err;
};

struct susfs_abi_enabled_features {
	char enabled_features[SUSFS_ABI_ENABLED_FEATURES_SIZE];
	int err;
};

static size_t susfs_append_feature(char *buf, size_t pos, size_t max_len,
				   const char *feat)
{
	size_t flen = strlen(feat);

	if (pos + flen + 1 >= max_len)
		return pos;
	memcpy(buf + pos, feat, flen);
	buf[pos + flen] = '\n';
	return pos + flen + 1;
}

int ksu_susfs_reboot_supercall(unsigned int cmd, void __user *arg)
{
	int error = -EOPNOTSUPP;

	if (current_uid().val != 0)
		return -EPERM;

	mutex_lock(&susfs_control_mutex);
	switch (cmd) {
	case CMD_SUSFS_SHOW_VERSION: {
		struct susfs_abi_version ver;

		memset(&ver, 0, sizeof(ver));
		strlcpy(ver.susfs_version, SUSFS_VERSION, sizeof(ver.susfs_version));
		ver.err = 0;
		error = copy_to_user(arg, &ver, sizeof(ver)) ? -EFAULT : 0;
		break;
	}
	case CMD_SUSFS_SHOW_VARIANT: {
		struct susfs_abi_variant var;

		memset(&var, 0, sizeof(var));
		strlcpy(var.susfs_variant, SUSFS_VARIANT, sizeof(var.susfs_variant));
		var.err = 0;
		error = copy_to_user(arg, &var, sizeof(var)) ? -EFAULT : 0;
		break;
	}
	case CMD_SUSFS_SHOW_ENABLED_FEATURES: {
		struct susfs_abi_enabled_features *feat;
		size_t pos = 0;

		feat = kzalloc(sizeof(*feat), GFP_KERNEL);
		if (!feat) {
			error = -ENOMEM;
			break;
		}
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_SUS_PATH");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_SUS_MOUNT");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT");
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_SUS_KSTAT");
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_TRY_UMOUNT");
#endif
#ifdef CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT");
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_SPOOF_UNAME");
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_ENABLE_LOG");
#endif
#ifdef CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS");
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG");
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_OPEN_REDIRECT");
#endif
#ifdef CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT
		pos = susfs_append_feature(feat->enabled_features, pos,
					   SUSFS_ABI_ENABLED_FEATURES_SIZE,
					   "CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT");
#endif
		feat->err = 0;
		error = copy_to_user(arg, feat, sizeof(*feat)) ? -EFAULT : 0;
		kfree(feat);
		break;
	}
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
	case CMD_SUSFS_ADD_SUS_PATH:
	case CMD_SUSFS_ADD_SUS_PATH_LOOP:
		error = susfs_add_sus_path(arg);
		break;
	case CMD_SUSFS_SET_ANDROID_DATA_ROOT_PATH:
	case CMD_SUSFS_SET_SDCARD_ROOT_PATH:
		error = 0;
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
	case CMD_SUSFS_ADD_SUS_MOUNT:
		error = susfs_add_sus_mount(arg);
		break;
	case CMD_SUSFS_HIDE_SUS_MNTS_FOR_NON_SU_PROCS:
	case CMD_SUSFS_UMOUNT_FOR_ZYGOTE_ISO_SERVICE:
		error = 0;
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
	case CMD_SUSFS_ADD_SUS_KSTAT:
	case CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY:
		error = susfs_add_sus_kstat(arg);
		break;
	case CMD_SUSFS_UPDATE_SUS_KSTAT:
		error = susfs_update_sus_kstat(arg);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_TRY_UMOUNT
	case CMD_SUSFS_ADD_TRY_UMOUNT:
		error = susfs_add_try_umount(arg);
		break;
	case CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS:
		susfs_run_try_umount_for_current_mnt_ns();
		error = 0;
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
	case CMD_SUSFS_SET_UNAME:
		error = susfs_set_uname(arg);
		if (copy_to_user((char __user *)arg + sizeof(struct st_susfs_uname),
				 &error, sizeof(error)))
			error = -EFAULT;
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	case CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG:
		error = susfs_set_cmdline_or_bootconfig(arg);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
	case CMD_SUSFS_ADD_OPEN_REDIRECT:
		error = susfs_add_open_redirect(arg);
		break;
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
	case CMD_SUSFS_ENABLE_LOG: {
		struct {
			bool enabled;
			int err;
		} log_cmd;
		if (copy_from_user(&log_cmd, arg, sizeof(log_cmd))) {
			error = -EFAULT;
			break;
		}
		susfs_set_log(log_cmd.enabled);
		log_cmd.err = 0;
		error = copy_to_user(arg, &log_cmd, sizeof(log_cmd)) ? -EFAULT : 0;
		break;
	}
#endif
	default:
		break;
	}
	mutex_unlock(&susfs_control_mutex);
	return error;
}

static int zygisk_stealth_feature_get(u64 *value)
{
	*value = READ_ONCE(susfs_zygisk_stealth_enabled) ? 1 : 0;
	return 0;
}

static int zygisk_stealth_feature_set(u64 value)
{
	bool enable = value != 0;

	WRITE_ONCE(susfs_zygisk_stealth_enabled, enable);
	pr_info("susfs: zygisk_stealth set to %d\n", enable);
	return 0;
}

static const struct ksu_feature_handler zygisk_stealth_handler = {
	.feature_id = KSU_FEATURE_ZYGISK_STEALTH,
	.name = "zygisk_stealth",
	.get_handler = zygisk_stealth_feature_get,
	.set_handler = zygisk_stealth_feature_set,
};

void __init ksu_susfs_feature_init(void)
{
	if (ksu_register_feature_handler(&zygisk_stealth_handler))
		pr_err("susfs: failed to register zygisk_stealth feature handler\n");
}
