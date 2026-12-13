# 智能选区与放大镜 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 三种候选从哪里来

1. [controls.cpp](../../src/controls.cpp) 的 `Smart::windows` 记录窗口层叠顺序、边界和客户区。鼠标命中的首个窗口是外层候选，指向系统标题栏可选整个窗口。
2. [regions.cpp](../../src/regions.cpp) 的 `Smart::regions` 在冻结原图内抽样寻找直边并验证矩形，利用贯穿分隔线识别表格。候选围绕指针由小到大嵌套，窗口用于兜底。
3. [Capture::recommend](../../src/capture.cpp) 在有目标窗口时安排 45 毫秒后的检查。工作线程通过 Windows UI Automation 查询控件类型和边界。`Smart::combine` 裁剪到窗口，过滤不包含指针、近似重复或破坏嵌套关系的矩形。只用几何与角色，不读取控件正文。

图像、表格和数据网格优先。小图标及小型按钮通常需向下滚轮选择。遮挡内容无法从冻结像素恢复，自绘页面缺少明显边界时可直接拖动。参见[推荐示例](../smart.png)和[早期验收](../smart-capture-acceptance.md)。

## 取色独立于推荐

`smartSelect` 和 `magnifier` 分别控制候选与放大镜。[lens.cpp](../../src/lens.cpp) 从原图取色并显示全局坐标，候选位置避开鼠标和尺寸标签，尽量少盖住选区。无安全位置时隐藏。无选区时方向键每次一像素，`Ctrl+C` 复制大写 `#RRGGBB`，不产生截图历史。
