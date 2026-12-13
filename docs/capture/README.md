# 截图会话 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 从热键到冻结画面

[Assistant::perform](../../src/assistant.cpp) 关闭环形菜单，隐藏保存通知、悬停提示及桌宠，置 `shooting`。等待 18 毫秒并调用 `DwmFlush`，再抓取虚拟桌面。已打开的工具箱会保留在画面中。读图失败会提示并按取消收尾。

[capture.cpp](../../src/capture.cpp) 用 `desktopRect` 获取虚拟桌面范围，`grabPixels` 通过 GDI 复制像素并在释放位图前做深拷贝。`Capture::begin` 接收原图、原点和可选初始区域，清理上次异步查询和工具状态。[capture.h](../../src/capture.h) 定义当前会话字段。

## 三套坐标

| 坐标 | 示例与转换 |
| --- | --- |
| 屏幕全局 | 虚拟桌面左上角为 `origin`，左侧或上方副屏可为负数。输出矩形为 `selection.translated(origin)` |
| 遮罩局部 | `background`、`hovered` 和 `selection` 共用冻结图坐标。窗口和鼠标全局坐标减去 `origin` 后比较 |
| 选区局部 | `Editor` 使用 `background.copy(selection)`，标注位置再减 `selection.topLeft()` |

例如原点为 `(-1920, 0)`、选区起点为 `(100, 80)`，贴图初始全局位置是 `(-1820, 80)`。遮罩上的 `(110, 95)` 对应选区里的 `(10, 15)`。菜单 DPI 倍率不能参与这三步转换。

## 结果交接

`Capture::finish` 收起控件、释放原图及编辑状态，通过 `onDone` 交付动作、图像与全局矩形。[长图](../long-capture/README.md)可以接管会话。最终是否保存、提示和写历史由[输出模块](../output/README.md)统一决定。
