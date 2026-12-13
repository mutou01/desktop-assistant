# 场景启动 · 现有设计

[模块索引](../README.md) · [设计规范与验收](design.md)

## 从表格到进程

[settings.cpp](../../src/settings.cpp) 中 `buildScenes` 建立编辑页，`readScene` 把表格行读回草稿，`loadScene` 切换当前组。支持多选本地程序和添加文件夹。上移下移交换整条任务，参数、延迟和跳过标记跟着路径一起移动。

[profile.h](../../src/profile.h) 的 `Scene` 包含 `name/key/items`，每行是 `Task{path,args,delay,skip}`。“启动本组”读取当前草稿立即执行。热键、托盘和环形菜单使用已提交的场景。保存前试运行不会自动保存修改。

[Assistant::launch](../../src/assistant.cpp) 拒绝空组及并发启动，汇总结果。[Launcher::start](../../src/launcher.h) 复制场景，`step` 通过单次定时器逐项发起，结果回调后安排下一项。跳过、失败均继续后续项。上一项发出后开始计算下一项延迟，不等待程序打开窗口或退出。

例如延迟分别为 500 和 1000 毫秒时，第一项也先等 500 毫秒，第二项在第一项发出并报告后再等 1000 毫秒。延迟范围为 0 至 600000 毫秒。
