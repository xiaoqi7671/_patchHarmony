# Changelog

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
