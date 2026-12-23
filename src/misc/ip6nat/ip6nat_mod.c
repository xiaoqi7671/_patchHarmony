// SPDX-License-Identifier: GPL-2.0-only
/*
 * Self-contained IPv6 ip6tables nat table module for GKI 5.10.
 */

#include <linux/init.h>
#include <linux/module.h>

#include "../../compat/ds_compat.h"
#include "ip6nat.h"

static int __init droid_lkm_ip6nat_mod_init(void)
{
	int ret;

	ret = ds_compat_init("droid_lkm_ip6nat", "droid_lkm_");
	if (ret) {
		ip6nat_err("kallsyms recovery failed: %d\n", ret);
		return ret;
	}

	ret = droid_lkm_misc_ip6nat_init();
	if (ret)
		return ret;

	ip6nat_info("loaded\n");
	return 0;
}

static void __exit droid_lkm_ip6nat_mod_exit(void)
{
	droid_lkm_misc_ip6nat_exit();
	ip6nat_info("unloaded\n");
}

module_init(droid_lkm_ip6nat_mod_init);
module_exit(droid_lkm_ip6nat_mod_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("self-contained IPv6 ip6tables nat table for GKI 5.10");
