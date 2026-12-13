# 应用调度 · 设计规范与验收

[模块索引](../README.md) · [现有设计](README.md)

## 隐藏原因独立维护

`updateVisibility` 仅在 `!userHidden && !shooting && !isFullscreen()` 时显示桌宠。手动隐藏是会话状态，启动时由设置初始化。全屏避让和截图是临时条件。

- 进入隐藏状态时关闭环形菜单。退出截图重新计算三个条件，不能无条件显示桌宠或清除[贴边方向](../pet/design.md)。
- 识别前台全屏时排除桌面、任务栏、最小化窗口和本进程。留意多屏下前台窗口所属的显示器。
- 新增桌宠动作同时查 [pet.cpp](../../src/pet.cpp) 的可选动作与名称、`Settings::refreshActions`、`Assistant::perform`、`refreshMenus` 和持久化标识。需要全局热键时再接入 `shortcuts`、`validate` 与绑定失败恢复流程。

## 快捷键冲突

字母或数字需要 Ctrl、Alt、Win 中至少一种修饰键。另支持 F1 至 F11 和 Print。内部重复按实际键码与修饰键识别。外部占用仍可能使 Windows 注册失败，保存时需回绑旧配置。见[设置提交](../settings/design.md)。

## 如何复核

- 启动链路选 `app_start`。它只验证临时配置能启动和退出。
- 可见性逻辑查 [checks.cpp](../../tests/checks.cpp) 的 `behavior` 和 [edge.cpp](../../tests/edge.cpp) 的 `pet_edges`。手动隐藏后完成一次截图应保持隐藏。全屏期间解除手动隐藏，退出全屏才出现。
- 右键入口或快捷键排版选 [context_menu.cpp](../../tests/context_menu.cpp) 的 `context_menus`。真实全局按键占用可在隔离桌面验证，记录占用组合及旧键能否继续工作。
