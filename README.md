# droid_lkm

English | [中文](README_zh.md)

> Personal fork of [`Dere3046/_patchHarmony`](https://github.com/Dere3046/_patchHarmony).

## Download

- [Latest fork release — phDroid module zip](https://github.com/xiaoqi7671/_patchHarmony/releases/latest)
- [All releases](https://github.com/xiaoqi7671/_patchHarmony/releases)

Out-of-tree kernel modules that provide missing namespace and IPC features
(`CONFIG_SYSVIPC`, `CONFIG_POSIX_MQUEUE`, `CONFIG_PID_NS`, `CONFIG_IPC_NS`)
for stock GKI kernels. It enables container runtimes like Droidspaces without
kernel recompilation or struct layout modifications, preserving vendor module
compatibility.

## Support Matrix

| Kernel Version | Android Version | Target |
| :--- | :--- | :--- |
| **5.10** | Android 12 | `android12-5.10` |

This fork is **Android 12 / GKI 5.10 only**. The validated monolithic
`droid_lkm_misc.ko` keeps the 5.10 user namespace and `xt_addrtype` support
(fake user namespaces for selected sandbox workloads; rootless containers are
unsupported). `droid_lkm_ip6nat.ko` is a self-contained IPv6 ip6tables `nat`
table module for 5.10, with no dependency on a misc host API.

With `CONFIG_PID_NS=n`, the `main` backend retains published PID namespaces
until reboot because the kernel can still hold uncounted references. The
system-wide limit is 4096 per boot; further creation fails with `ENOSPC`.
Check `pidns objects` in `/proc/droid_lkm/features` before long runs.

## Contributors

See [CONTRIBUTORS.md](CONTRIBUTORS.md).

## Credits

See [CREDITS.md](CREDITS.md).

## License

[GPL-2.0](LICENSE)
