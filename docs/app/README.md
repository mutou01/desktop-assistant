# 应用调度 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 程序如何保持运行

[main.cpp](../../src/main.cpp) 在创建 Qt 应用前禁用自动高 DPI 缩放并指定 96 DPI，让桌面抓取与选区共用物理像素。应用标识为 `Nuomi/Mochi`，使用浅色 Fusion 和微软雅黑。关闭最后一个窗口仍驻留托盘。正常启动使用 Windows 会话内互斥量 `Local\NuomiDesktop.Mochi.1`，重复启动直接退出。

[assistant.cpp](../../src/assistant.cpp) 中的 `Assistant` 持有桌宠、托盘、工具箱、截图遮罩、长图面板及历史对象。[assistant.h](../../src/assistant.h) 可查各回调和生命周期。`--check` 在临时目录保存空截图、贴图热键配置，绕过常规单实例和真实启动项入口，短暂运行后退出。

## 动作如何抵达功能

| 入口 | 行为 |
| --- | --- |
| [keys.h](../../src/keys.h) 中的 `Keys` | 注册 Windows 全局热键，默认 `Ctrl+Alt+A` 截图、`Ctrl+Alt+P` 剪贴板贴图，场景可留空 |
| 单击托盘 / 桌宠右键 | `show` 解除手动隐藏，`manage` 打开管理菜单 |
| `settings` / `preferences` | 工具箱未打开时分别进入启动场景页和截图与隐私页。已打开时激活原窗口，保留编辑 |
| `scenes` / `scene:<名称>` | 展开场景菜单或按名称执行。场景列表为空时进入工具箱 |
| `history` / `pin` | 历史未开启时引导至截图与隐私。贴图从当前剪贴板读图 |

`perform` 遇截图进行中或活动模态窗口会提前返回。截图的收尾和长图交接见[截图会话](../capture/README.md)。
