# droid_lkm

[English](README.md) | 中文

> [`Dere3046/_patchHarmony`](https://github.com/Dere3046/_patchHarmony) 的个人 fork。

## 下载

- [最新 fork 发布 — phDroid 模块 zip](https://github.com/xiaoqi7671/_patchHarmony/releases/latest)
- [所有发布版本](https://github.com/xiaoqi7671/_patchHarmony/releases)

面向原生 GKI 内核的树外内核模块，用于补全缺失的命名空间与 IPC 特性
（`CONFIG_SYSVIPC`、`CONFIG_POSIX_MQUEUE`、`CONFIG_PID_NS`、`CONFIG_IPC_NS`）。
无需重新编译内核或修改结构体布局，即可支持 Droidspaces 等容器运行时，同时保持与厂商模块的兼容性。

## 支持矩阵

| 内核版本 | Android 版本 | 目标 |
| :--- | :--- | :--- |
| **5.10** | Android 12 | `android12-5.10` |

本 fork **仅支持 Android 12 / GKI 5.10**。`droid_lkm_misc.ko` 保留已验证可用的
5.10 单体实现（内置 user namespace 与 `xt_addrtype`，面向部分沙盒场景的模拟用户
命名空间，**不支持 Rootless 容器**）。`droid_lkm_ip6nat.ko` 是面向 5.10 的自包含
IPv6 ip6tables `nat` 表模块，不依赖 misc 宿主 API。

在 `CONFIG_PID_NS=n` 的内核上，内核仍可能持有未计数的引用，因此 `main` 后端将已发布的
PID 命名空间保留到重启。每次启动全局累计上限为 4096 个，达到上限后新建返回 `ENOSPC`。
长期运行时可查看 `/proc/droid_lkm/features` 中的 `pidns objects`。

## 贡献者

见 [CONTRIBUTORS.md](CONTRIBUTORS.md)。

## 致谢

见 [CREDITS.md](CREDITS.md)。

## 许可证

[GPL-2.0](LICENSE)
