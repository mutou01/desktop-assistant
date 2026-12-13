# 构建、验证与交付 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 版本从哪里来

[CMakeLists.txt](../../CMakeLists.txt) 的 `project(Mochi VERSION …)` 生成 [Windows 资源](../../src/mochi.rc.in) 中的 FileVersion 与 ProductVersion。工具箱侧栏“本机运行”及设置页“当前版本”读取 `QCoreApplication::applicationVersion()` 的前三段。打包脚本从可执行文件读取版本写入指南和压缩包名。不要在界面写死旧版本或用最近的压缩包名代表运行版本。

## 如何只验证受影响的部分

Windows x64，C++20，Qt 6.8 的 Widgets 和 Test。当前记录环境用 Qt 6.8.3、MinGW 13.1.0、Ninja。环境与 CMake 配置步骤见[根文档](../../README.md)的“在本机重新构建”。`.local` 为本机工具布局。以下示例假定已配置 `build` 和 Qt 插件路径，仅验证工具箱缩放。

```powershell
cmake --build build --target toolbox_scale_check
if ($LASTEXITCODE -eq 0) {
    ctest --test-dir build -R '^toolbox_scale$' --output-on-failure
}
```

按模块规范选取用例，再从下表找构建目标。每行按相同顺序一一对应，注意 `app_start` 直接运行主程序。

| CTest 用例 | CMake 构建目标 | 环境 |
| --- | --- | --- |
| `behavior`、`smart_capture` | `checks`、`smart_check` | 离屏 |
| `preferences`、`saving`、`login_preferences` | `preferences_check`、`saving_check`、`login_check` | 离屏、临时配置 |
| `app_start` | `Mochi` | `--check` 启动自检 |
| `pet_edges`、`pet_edges_windows` | 两者均为 `edge_check` | 前者离屏，后者 Windows 桌面 |
| `sleeping_pet`、`ring_edges` | `pet_render`、`ring_render` | 桌面，睡眠测试需要等待 |
| `scene_table`、`toolbox_scale`、`dropdowns` | `scene_table_check`、`toolbox_scale_check`、`dropdown_check` | 桌面 |
| `context_menus`、`pin_menu` | `context_menu_check`、`pin_menu_check` | 桌面 |
| `capture_toolbar`、`smart_desktop` | `toolbar_check`、`smart_desktop` | 桌面 |

[desktop.cpp](../../tests/desktop.cpp) 构建为 `desktop_check`，是单独运行的桌面程序。交互用例可能移动指针、打开窗口或读取真实屏幕。验证前关闭无关敏感内容，复核生成图再考虑纳入文档。
