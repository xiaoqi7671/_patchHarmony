# Changelog

## 3.0.0 — 2026-12-23

### 重构
- 项目收敛为 **Android 12 / GKI 5.10 专用分支**：移除 5.15–6.18 多 KMI 构建矩阵、相关条件编译入口与 CI 目标。
- 回退到已验证的 5.10 单体 `droid_lkm_misc.ko`（内置 user namespace 与 `xt_addrtype`），不再使用上游 5.15+ 的独立 `droid_lkm_userns.ko` / `droid_lkm_xt.ko` 拆分路线。
- `droid_lkm_ip6nat.ko` 改为自包含模块：自行通过 KallRecon 解析符号，不依赖 `droid_lkm_misc_api_v1`；保留 `__nocfi noinline` raw 调用路径、`probe_only` 与 `table_only` 分级验证参数。
- 模块加载脚本按 `droid_lkm → droid_lkm_vendor → droid_lkm_misc → droid_lkm_ip6nat` 排序，升级时自动清理旧拆分模块配置并补入 ip6nat；WebUI 增加 ip6nat 状态展示与独立开关。
- GitHub Actions 收敛到 `android12-5.10` 单目标并校验 4 个 ko，删除此前失败的 Module zip 运行记录。

## 2.1.2 — 2026-12-22

### 修复
- 修复 Android 12 / 5.10 无 BTF 环境下 `task_struct.atomic_flags` 未锚定，导致普通用户创建 fake user namespace（`unshare -Ur`）被直接拒绝并返回 `EPERM` 的问题；现在通过已校验的 `task_struct.pid` 偏移稳定推导 `atomic_flags`，普通用户可正常写入 `PFA_NO_NEW_PRIVS` 并创建容器命名空间。
- 修复 `userns chroot` 因同一布局项缺失而始终显示 `unsupported` 的问题。

## 2.1.1 — 2026-12-22

### 新增
- 新增 `droid_lkm_misc.ko` 扩展模块：提供模拟 user namespace（`userns`）与 `xt_addrtype`，适配 Android 12 / 5.10 GKI。
- WebUI 增加扩展兼容与厂商兼容模块状态展示，并支持 `droid_lkm_misc` 的配置、参数展示与升级迁移。

### 修复
- 修复 WebUI 解析 `/proc/droid_lkm/features` 时，`pidns objects ...` / `ipcns objects ...` 统计行覆盖运行状态，导致错误显示“命名空间未激活 / PID 未启用 / IPC 未启动”。
- 修复 WebUI 顶部已加载模块栏漏显示 `droid_lkm_misc` 的问题。
- 修复 `droid_lkm_misc` 在 5.10 上的 user namespace 生命周期与并发问题，增强 5.15–6.12 兼容性与 LTO 支持。

### 文档
- README 与发布链接切换到个人 fork。
