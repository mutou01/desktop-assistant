# 工具箱与公共控件 · 设计规范与验收

[模块索引](../README.md) · [现有设计](README.md)

## 先分清是哪一种弹出层

| 症状 | 修改入口与约束 | 样例 |
| --- | --- | --- |
| 右键出现省略号、快捷键压住文字 | [menu.h](../../src/menu.h) 的 `styleMenu` 统一字体、内边距和最小宽度。按当前屏幕逻辑 DPI 限制在 1 至 1.5 倍，基础最小宽 168。菜单复用时重新取屏幕，定位要考虑实际大小和任务栏 | [管理菜单](../manage-menu-after.png) · [贴图](../pin-menu-after.png) |
| 组合框下拉项堆叠 | [toolbox_combo.h](../../src/toolbox_combo.h) 与 `settings.cpp` 共同处理列表、文字与箭头。让实际行高容纳字体，缩放后箭头仍能点击 | [场景](../scene-menu-after.png) · [双击动作](../double-click.png) |
| “文字”等悬停提示挡住光标 | [hover_tip.cpp](../../src/hover_tip.cpp) 的 `HoverTip::present` 用实际字宽、换行高度和光标高度定位。主栏和样式栏合算占位，优先下方，空间不足换边，放不下时隐藏 | [工具提示](../toolbar-tip.png) |

`Assistant::eventFilter` 还覆盖 Qt 编辑框自身创建的菜单。修改右键公共样式时查托盘、场景子菜单、贴图、输入框与[标注选项](../annotation/design.md)。名称中的 `&` 与制表符需转义或替换，给快捷键单独留位。

## 窗口验收

- [toolbox_scale.cpp](../../tests/toolbox_scale.cpp) 的 `toolbox_scale` 检查四页切换、最大化、连续缩放与还原。手工补查未保存的路径和焦点，按钮热区与视觉一致。计算字体后再设行高，避免抖动和裁字。
- 下拉框与动态版本选 [dropdown.cpp](../../tests/dropdown.cpp) 的 `dropdowns`。右键选 [context_menu.cpp](../../tests/context_menu.cpp) 的 `context_menus`，贴图定位选 [pin_menu.cpp](../../tests/pin_menu.cpp) 的 `pin_menu`。检查靠近右下角时菜单仍完整可读。
