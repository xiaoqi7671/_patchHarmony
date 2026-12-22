// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2026 dere3046
 */

#include <linux/sched.h>
#include <linux/cred.h>
#include <linux/pid.h>
#include <linux/pid_namespace.h>
#include <linux/nsproxy.h>
#include <net/net_namespace.h>

#include "misc.h"
#include "misc_scope.h"

extern struct user_namespace *droid_lkm_userns_init_uns;

/*
 * a container task runs under a namespace object this project made, the fake user namespace
 * or the fake pid namespace. both fields exist with CONFIG_USER_NS=n and CONFIG_PID_NS=n, so
 * scope needs no cross module call
 */
bool droid_lkm_misc_is_container_task(struct task_struct *task)
{
	if (!task)
		return false;

	if (__task_cred(task)->user_ns != droid_lkm_userns_init_uns)
		return true;

	struct pid_namespace *init_pid = (struct pid_namespace *)
		droid_lkm_misc_sym("init_pid_ns");
	return init_pid && task_active_pid_ns(task) != init_pid;
}

bool droid_lkm_misc_is_container_net(const struct net *net)
{
	struct net *init_net = (struct net *)droid_lkm_misc_sym("init_net");
	if (!net || !init_net || net == init_net)
		return false;

	return net->user_ns != droid_lkm_userns_init_uns;
}
