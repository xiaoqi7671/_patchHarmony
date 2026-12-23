// SPDX-License-Identifier: GPL-2.0-only
#ifndef DROID_LKM_IP6NAT_H
#define DROID_LKM_IP6NAT_H

#include <linux/kernel.h>

#define DROID_LKM_IP6NAT_TAG "droid_lkm_ip6nat"
#define ip6nat_info(fmt, ...) pr_info("[" DROID_LKM_IP6NAT_TAG "] " fmt, ##__VA_ARGS__)
#define ip6nat_warn(fmt, ...) pr_warn("[" DROID_LKM_IP6NAT_TAG "] " fmt, ##__VA_ARGS__)
#define ip6nat_err(fmt, ...) pr_err("[" DROID_LKM_IP6NAT_TAG "] " fmt, ##__VA_ARGS__)

int droid_lkm_misc_ip6nat_init(void);
void droid_lkm_misc_ip6nat_exit(void);

#endif
