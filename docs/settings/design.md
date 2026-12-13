# 设置与持久化 · 设计规范与验收

[模块索引](../README.md) · [现有设计](README.md)

## 保存顺序与失败恢复

[Assistant::commit](../../src/assistant.cpp) 是跨模块提交点。增加设置需要同时核对默认值、旧 JSON 缺字段、显示、收集、序列化、运行时应用和恢复默认。

1. 表单检查保存位置以及环形菜单 1 至 8 项。[validate](../../src/keys.h) 校验热键、场景名称、本地路径和皮肤。目录、前缀、模式或日期分组变更时用 `checkPictures` 做可写探测，可能创建目录。
2. Windows 尝试新热键，失败回绑原配置。合入当前桌宠坐标与方向，防止编辑期间移动后被旧草稿覆盖。
3. 自启动开关改变时尝试更新启动项。失败恢复原热键。若随后 JSON 写入失败，再尝试恢复原启动项，回滚失败需明确提示用户检查。
4. 成功后才替换 `prefs`，应用桌宠配置并刷新菜单。失败保留表单与错误提示。原子写仅覆盖单个配置文件，外部状态靠上述补偿步骤恢复。

## 兼容旧版

- `General::read` 对 `namingVersion` 小于 2 且前缀恰为“糯米”的旧配置改用 `mochi`。当时无法区分同名字面值与默认值。新版写入版本 2，保留显式中文前缀和自定义目录。默认目录存空串，使用时解析。
- [login.h](../../src/login.h) 只管理 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 下的 `Nuomi.Mochi`，值为带引号的本地程序路径加 `--login`。发现同名陌生值或读回值变化要停止。移动程序后手动启动可询问更新路径，登录启动时不反复询问。

## 验收入口

[preferences.cpp](../../tests/preferences.cpp) 的 `preferences` 检查旧配置、取消、重置和保存重开。[login.cpp](../../tests/login.cpp) 的 `login_preferences` 使用测试存储验证启动项，不操作真实登录项。涉及落盘再读[输出规范](../output/design.md)。手动复核可在编辑期间移动桌宠，保存后确认位置未跳回。
