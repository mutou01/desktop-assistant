# 设置与持久化 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 配置归属

[profile.h](../../src/profile.h) 定义 `Profile`、`General`、`Scene` 与 `Task`，配置为 `%LOCALAPPDATA%\Nuomi\Mochi\profile.json`。JSON 明文含路径和启动参数。缺文件时使用默认值，保存通过 `QSaveFile` 提交。复现只需构造相关字段和临时目录。

| 所属页 | 字段及默认行为 |
| --- | --- |
| 启动场景 | `scenes` 初始为空。每组持有名称、热键及有序任务 |
| 桌宠与菜单 | `energy=1`，`doubleClick=capture`。默认环形菜单依次为截图、场景、贴图、工具箱、历史。贴边、探头、记忆均开 |
| 截图与隐私 | `captureKey`、`pinKey`，`smartSelect`、`magnifier` 默认开，`history` 默认关 |
| 设置 | `general` 管理开机启动、启动隐藏与[保存偏好](../output/README.md)。启动与隐藏默认关 |
| 运行位置 | `x/y` 为完整桌宠窗口坐标。`dockX/dockY` 仅接受单位方向，禁用贴边或记忆时不恢复方向 |

## 两类操作

[settings.cpp](../../src/settings.cpp) 的 `openPage` 从当前偏好填充草稿，`value` 收集四页内容。[general.cpp](../../src/general.cpp) 的“恢复本页默认设置”限于常规设置页，保存后才提交。“启动时隐藏桌宠”下次启动生效。

拖动桌宠、恢复桌宠位置、启动本组、确认清空历史直接生效。取消只丢弃未提交的表单修改。启动项状态在 `Assistant::start` 根据当前用户实际注册值校正。
