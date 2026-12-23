// SPDX-License-Identifier: GPL-2.0-only
/*
 * IPv6 ip6tables nat table, ported from 5.10 net/ipv6/netfilter/ip6table_nat.c.
 *
 * The target kernel ships CONFIG_NF_NAT and CONFIG_NETFILTER_XT_TARGET_MASQUERADE,
 * but omits CONFIG_IP6_NF_NAT, which is only the table/registration side.  Resolve
 * the exported netfilter entry points through KallRecon (ds_compat_sym) so this stays a self-contained
 * module and works with trimmed ksym exports.
 */

#include <linux/module.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv6.h>
#include <linux/netfilter_ipv6/ip6_tables.h>
#include <linux/ipv6.h>
#include <net/ipv6.h>
#include <net/net_namespace.h>
#include <net/netfilter/nf_nat.h>

#include "../../compat/ds_compat.h"
#include "ip6nat.h"

struct droid_lkm_ip6nat_ksym {
	typeof(&ip6t_alloc_initial_table)	ip6t_alloc_initial_table;
	typeof(&ip6t_register_table)		ip6t_register_table;
	typeof(&ip6t_unregister_table)		ip6t_unregister_table;
	typeof(&ip6t_unregister_table_exit)	ip6t_unregister_table_exit;
	typeof(&ip6t_do_table)			ip6t_do_table;
	typeof(&nf_nat_ipv6_register_fn)	nf_nat_ipv6_register_fn;
	typeof(&nf_nat_ipv6_unregister_fn)	nf_nat_ipv6_unregister_fn;
	typeof(&register_pernet_subsys)		register_pernet_subsys;
	typeof(&unregister_pernet_subsys)	unregister_pernet_subsys;
	struct net				*init_net;
};

static struct droid_lkm_ip6nat_ksym droid_lkm_ip6nat_ks;
static bool droid_lkm_ip6nat_registered;
static bool probe_only;
static bool table_only;

module_param(probe_only, bool, 0444);
MODULE_PARM_DESC(probe_only, "resolve and verify symbols only, do not register hooks/tables");
module_param(table_only, bool, 0444);
MODULE_PARM_DESC(table_only, "register only the IPv6 nat table, without NAT lookup hooks or pernet ops");

static int ip6table_nat_table_init(struct net *net);

static const struct xt_table nf_nat_ipv6_table = {
	.name		= "nat",
	.valid_hooks	= (1 << NF_INET_PRE_ROUTING) |
			  (1 << NF_INET_POST_ROUTING) |
			  (1 << NF_INET_LOCAL_OUT) |
			  (1 << NF_INET_LOCAL_IN),
	.me		= THIS_MODULE,
	.af		= NFPROTO_IPV6,
	.table_init	= ip6table_nat_table_init,
};

/*
 * All indirect calls into kernel text must be made from __nocfi functions.
 * The target addresses come from KallRecon (function entry addresses), while
 * CONFIG_CFI_CLANG validates indirect call targets against the kernel's CFI
 * jump table.  Calling a kallsyms address from a CFI-instrumented function
 * triggers "__cfi_slowpath" and panics on the device.  The exported wrappers
 * below stay CFI-valid for callbacks invoked by the kernel, and call __nocfi
 * helpers for the resolved kernel entry points.
 */
static __nocfi noinline unsigned int
ip6table_nat_do_chain_raw(void *priv, struct sk_buff *skb,
			  const struct nf_hook_state *state)
{
	return droid_lkm_ip6nat_ks.ip6t_do_table(skb, state,
						 state->net->ipv6.ip6table_nat);
}

static unsigned int ip6table_nat_do_chain(void *priv,
					  struct sk_buff *skb,
					  const struct nf_hook_state *state)
{
	return ip6table_nat_do_chain_raw(priv, skb, state);
}

static const struct nf_hook_ops nf_nat_ipv6_ops[] = {
	{
		.hook		= ip6table_nat_do_chain,
		.pf		= NFPROTO_IPV6,
		.hooknum	= NF_INET_PRE_ROUTING,
		.priority	= NF_IP6_PRI_NAT_DST,
	},
	{
		.hook		= ip6table_nat_do_chain,
		.pf		= NFPROTO_IPV6,
		.hooknum	= NF_INET_POST_ROUTING,
		.priority	= NF_IP6_PRI_NAT_SRC,
	},
	{
		.hook		= ip6table_nat_do_chain,
		.pf		= NFPROTO_IPV6,
		.hooknum	= NF_INET_LOCAL_OUT,
		.priority	= NF_IP6_PRI_NAT_DST,
	},
	{
		.hook		= ip6table_nat_do_chain,
		.pf		= NFPROTO_IPV6,
		.hooknum	= NF_INET_LOCAL_IN,
		.priority	= NF_IP6_PRI_NAT_SRC,
	},
};

static __nocfi noinline int ip6t_nat_register_lookups(struct net *net)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(nf_nat_ipv6_ops); i++) {
		ret = droid_lkm_ip6nat_ks.nf_nat_ipv6_register_fn(net,
								   &nf_nat_ipv6_ops[i]);
		if (ret) {
			while (i)
				droid_lkm_ip6nat_ks.nf_nat_ipv6_unregister_fn(net,
										&nf_nat_ipv6_ops[--i]);
			return ret;
		}
	}

	return 0;
}

static __nocfi noinline void ip6t_nat_unregister_lookups(struct net *net)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(nf_nat_ipv6_ops); i++)
		droid_lkm_ip6nat_ks.nf_nat_ipv6_unregister_fn(net,
							       &nf_nat_ipv6_ops[i]);
}

static __nocfi noinline int ip6table_nat_register_table_raw(struct net *net)
{
	struct ip6t_replace *repl;
	int ret;

	if (net->ipv6.ip6table_nat)
		return 0;

	repl = droid_lkm_ip6nat_ks.ip6t_alloc_initial_table(&nf_nat_ipv6_table);
	if (repl == NULL)
		return -ENOMEM;
	ret = droid_lkm_ip6nat_ks.ip6t_register_table(net, &nf_nat_ipv6_table,
						       repl, NULL,
						       &net->ipv6.ip6table_nat);
	kfree(repl);
	return ret;
}

static __nocfi noinline int ip6table_nat_table_init_raw(struct net *net)
{
	int ret;

	ret = ip6table_nat_register_table_raw(net);
	if (ret < 0)
		return ret;

	ret = ip6t_nat_register_lookups(net);
	if (ret < 0) {
		droid_lkm_ip6nat_ks.ip6t_unregister_table(net,
							   net->ipv6.ip6table_nat,
							   NULL);
		net->ipv6.ip6table_nat = NULL;
	}
	return ret;
}

static int ip6table_nat_table_init(struct net *net)
{
	return ip6table_nat_table_init_raw(net);
}

static __nocfi noinline void ip6table_nat_net_pre_exit_raw(struct net *net)
{
	if (net->ipv6.ip6table_nat)
		ip6t_nat_unregister_lookups(net);
}

static void ip6table_nat_net_pre_exit(struct net *net)
{
	ip6table_nat_net_pre_exit_raw(net);
}

static __nocfi noinline void ip6table_nat_net_exit_raw(struct net *net)
{
	if (!net->ipv6.ip6table_nat)
		return;
	droid_lkm_ip6nat_ks.ip6t_unregister_table_exit(net,
						       net->ipv6.ip6table_nat);
	net->ipv6.ip6table_nat = NULL;
}

static void ip6table_nat_net_exit(struct net *net)
{
	ip6table_nat_net_exit_raw(net);
}

static __nocfi noinline void ip6table_nat_unregister_table_only_raw(struct net *net)
{
	if (!net->ipv6.ip6table_nat)
		return;
	droid_lkm_ip6nat_ks.ip6t_unregister_table_exit(net,
						       net->ipv6.ip6table_nat);
	net->ipv6.ip6table_nat = NULL;
}

static struct pernet_operations ip6table_nat_net_ops = {
	.pre_exit = ip6table_nat_net_pre_exit,
	.exit	= ip6table_nat_net_exit,
};

static int droid_lkm_ip6nat_resolve(void)
{
	struct {
		const char *name;
		void **slot;
	} syms[] = {
		{ "ip6t_alloc_initial_table", (void **)&droid_lkm_ip6nat_ks.ip6t_alloc_initial_table },
		{ "ip6t_register_table", (void **)&droid_lkm_ip6nat_ks.ip6t_register_table },
		{ "ip6t_unregister_table", (void **)&droid_lkm_ip6nat_ks.ip6t_unregister_table },
		{ "ip6t_unregister_table_exit", (void **)&droid_lkm_ip6nat_ks.ip6t_unregister_table_exit },
		{ "ip6t_do_table", (void **)&droid_lkm_ip6nat_ks.ip6t_do_table },
		{ "nf_nat_ipv6_register_fn", (void **)&droid_lkm_ip6nat_ks.nf_nat_ipv6_register_fn },
		{ "nf_nat_ipv6_unregister_fn", (void **)&droid_lkm_ip6nat_ks.nf_nat_ipv6_unregister_fn },
		{ "register_pernet_subsys", (void **)&droid_lkm_ip6nat_ks.register_pernet_subsys },
		{ "unregister_pernet_subsys", (void **)&droid_lkm_ip6nat_ks.unregister_pernet_subsys },
	};
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(syms); i++) {
		*syms[i].slot = (void *)ds_compat_sym(syms[i].name);
		if (!*syms[i].slot) {
			ip6nat_warn("ip6nat: %s not found\n", syms[i].name);
			return -ENOENT;
		}
	}

	droid_lkm_ip6nat_ks.init_net =
		(struct net *)ds_compat_sym("init_net");
	if (!droid_lkm_ip6nat_ks.init_net) {
		ip6nat_warn("ip6nat: init_net not found\n");
		return -ENOENT;
	}

	return 0;
}

/*
 * Every target must agree with the relative layout of the device kernel Image
 * (5.10.236-android12-9-00003-gfb24cf99ad97-ab14313284), independent of the
 * KASLR slide.  Abort before any registration if KallRecon returned a wrong or
 * ambiguous match.
 */
static int droid_lkm_ip6nat_verify_offsets(void)
{
	unsigned long base = (unsigned long)droid_lkm_ip6nat_ks.ip6t_do_table;
	struct {
		const char *name;
		unsigned long addr;
		long delta;
	} checks[] = {
		{ "ip6t_do_table", (unsigned long)droid_lkm_ip6nat_ks.ip6t_do_table, 0 },
		{ "ip6t_alloc_initial_table", (unsigned long)droid_lkm_ip6nat_ks.ip6t_alloc_initial_table, -460 },
		{ "ip6t_register_table", (unsigned long)droid_lkm_ip6nat_ks.ip6t_register_table, 1780 },
		{ "ip6t_unregister_table", (unsigned long)droid_lkm_ip6nat_ks.ip6t_unregister_table, 2772 },
		{ "ip6t_unregister_table_exit", (unsigned long)droid_lkm_ip6nat_ks.ip6t_unregister_table_exit, 2608 },
		{ "nf_nat_ipv6_register_fn", (unsigned long)droid_lkm_ip6nat_ks.nf_nat_ipv6_register_fn, -1690860 },
		{ "nf_nat_ipv6_unregister_fn", (unsigned long)droid_lkm_ip6nat_ks.nf_nat_ipv6_unregister_fn, -1689824 },
		{ "register_pernet_subsys", (unsigned long)droid_lkm_ip6nat_ks.register_pernet_subsys, -2969960 },
		{ "unregister_pernet_subsys", (unsigned long)droid_lkm_ip6nat_ks.unregister_pernet_subsys, -2971020 },
		{ "init_net", (unsigned long)droid_lkm_ip6nat_ks.init_net, 20150348 },
	};
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(checks); i++) {
		long got = (long)(checks[i].addr - base);

		if (got != checks[i].delta) {
			ip6nat_err("ip6nat: %s offset mismatch: got %ld expected %ld\n",
					   checks[i].name, got, checks[i].delta);
			return -EINVAL;
		}
	}
	return 0;
}

__nocfi noinline int droid_lkm_misc_ip6nat_init(void)
{
	int ret;

	ret = droid_lkm_ip6nat_resolve();
	if (ret)
		return ret;

	ret = droid_lkm_ip6nat_verify_offsets();
	if (ret)
		return ret;

	ip6nat_info("ip6nat: symbols verified, offsets match device image\n");

	if (probe_only) {
		ip6nat_info("ready (probe only: symbols verified)\n");
		return 0;
	}

	if (table_only) {
		ret = ip6table_nat_register_table_raw(droid_lkm_ip6nat_ks.init_net);
		if (ret)
			return ret;
		droid_lkm_ip6nat_registered = true;
		ip6nat_info("ready (table only registered)\n");
		return 0;
	}

	ret = droid_lkm_ip6nat_ks.register_pernet_subsys(&ip6table_nat_net_ops);
	if (ret)
		return ret;

	ret = ip6table_nat_table_init(droid_lkm_ip6nat_ks.init_net);
	if (ret) {
		droid_lkm_ip6nat_ks.unregister_pernet_subsys(&ip6table_nat_net_ops);
		return ret;
	}

	droid_lkm_ip6nat_registered = true;
	ip6nat_info("ready (IPv6 nat table registered)\n");

	return 0;
}

__nocfi noinline void droid_lkm_misc_ip6nat_exit(void)
{
	if (!droid_lkm_ip6nat_registered)
		return;
	droid_lkm_ip6nat_registered = false;

	if (table_only) {
		ip6table_nat_unregister_table_only_raw(droid_lkm_ip6nat_ks.init_net);
		return;
	}
	droid_lkm_ip6nat_ks.unregister_pernet_subsys(&ip6table_nat_net_ops);
}
