# 糯米桌面助手

Windows x64 的本地桌宠工具箱。程序由 C++20 和 Qt Widgets 编写，默认角色为原创小猫。无需账号、模型或网络服务，不包含文字识别、翻译、自动更新和远程插件。

![环形菜单](docs/menu.png)

## 0.2.8 工具箱大窗口布局

四个页面随窗口铺开。导航栏在常见宽屏下占窗口宽度约 18%，超宽窗口会限制导航栏宽度。表格、列表和输入框使用其余空间，文字与按钮仍等比例缩放到最高 300%。默认尺寸和小窗口滚动行为保留。

[启动场景调整前](docs/scene-before.png) · [调整后](docs/scene-wide.png) · [4K 原尺寸](docs/scene-maximized.png)

`tests/toolbox_scale.cpp` 同时检查四边间距、长路径列、导航宽度、四页切换、还原和连续拖动。定向验证命令见下方工具箱缩放说明。

## 0.2.7 桌宠贴边与探头

单击前后，桌宠与环形菜单中心共用绘制逻辑、尺寸和动画。屏幕边缘空间不足时，菜单会整体移入工作区。[等大菜单](docs/pet-ring.png) · [桌宠与菜单设置](docs/pet-options.png)

![左侧收起、探头和拖出](docs/peek.gif)

将桌宠拖到工作区任意外边缘 24 像素以内松手，约 300 毫秒收起。靠近露出的耳朵时探头，移开 600 毫秒后缩回。拖离边缘即可恢复。系统任务栏和相邻显示器的公共边界会被避开。内置形象转身探头，自定义图片保持原有朝向。只有手动拖动才触发新的贴边。

`src/pet.cpp` 管理绘制、工作区裁剪和鼠标操作。位置记录使用完整窗口的屏内坐标和边缘方向，关闭记忆后不保存方向。工具箱内的「恢复桌宠位置」立即解除贴边并回到主屏。截图、全屏避让或临时隐藏不会改写贴边记录。

用 `ctest --test-dir build -R '^(pet_edges|pet_edges_windows|ring_edges)$' --output-on-failure` 检查四边、模拟多屏、设置、Windows 命中区域和菜单尺寸。运行 `build/edge_check.exe -platform offscreen build/edge-demo --demo` 可按每秒 25 帧导出左侧贴边演示，画面来自桌宠控件。

## 0.2.6 工具箱等比缩放

四个页面以 930 × 590 的窗口内容区为基准，按可用宽高中的较小比例缩放控件，最高 300%。拖动边框和最大化时同步更新侧栏、字体、控件、表格及点击区域。小窗口保留原字号与滚动行为。桌宠、截图和贴图窗口独立布局。

[普通窗口](docs/general.png) · [4K 最大化](docs/toolbox-maximized.png)

`src/settings.cpp` 在窗口尺寸变化时从初始尺寸计算布局，`src/general.cpp` 调整设置页字段，`src/toolbox_combo.h` 绘制缩放后的下拉箭头。使用 `ctest --test-dir build -R '^(toolbox_scale|dropdowns|scene_table|preferences|app_start)$' --output-on-failure` 定向验证。窗口测试需要交互式桌面，截图输出在 `build/scale-frames`。

## 0.2.5 设置与截图保存

截图的默认目录为本机图片库下的 `MochiScreenshots`。图片库路径含非 ASCII 字符、指向已识别的同步目录或非本地磁盘时，使用 `%USERPROFILE%\Pictures\MochiScreenshots`。默认文件名示例为 `mochi-20261212-224925.png`。旧配置中的默认前缀「糯米」升级为 `mochi`，保留其他自定义前缀和目录，已有图片留在原处。

工具箱左侧第四项「设置」管理开机启动、启动时隐藏桌宠、截图位置、保存方式、命名、格式和通知。点击「保存设置」应用修改。启动项只在当前用户主动切换开关或确认修复路径时更新。退出或移动便携版之前，可在此关闭自启动。

![设置页](docs/general.png)

截图默认每次询问，切换到「直接保存」后点击保存即可写入文件。选择「自动保存」后，复制和贴图也会保存完成编辑的图片。文件同名时追加序号，目录不可写时可重试或另存。可识别的同步目录会出现提示，第三方同步工具仍由用户管理。[保存提示](docs/saved.png)

`src/general.cpp` 管理页面与目录提示，`src/pictures.cpp` 负责本地图片写入，`src/login.h` 管理当前用户的 Windows 登录启动项。`tests/preferences.cpp` 验证旧配置、页面布局和取消操作，`tests/saving.cpp` 验证文件内容、保存失败恢复和历史清理，`tests/login.cpp` 使用临时文件隔离启动项。可用 `ctest --test-dir build -R '^(preferences|saving|login_preferences)$' --output-on-failure` 定向验证。

## 0.2.3 截图工具菜单

[形状选项](docs/with-shapes.png)和[箭头选项](docs/arrows.png)改为纯文字菜单。选中工具后，主工具栏上的图标仍会随选择更新。

## 0.2.2 截图推荐框稳定性

在同一推荐区域内移动鼠标时，糯米会保留已识别的边界和遮罩，放大镜继续跟随鼠标。遇到更小的图片等目标仍可自动细选。滚轮手动选中的局部区域会保持到鼠标移出或再次滚动。移出区域、跨窗口或按住 Shift 时会重新判断。

`smart_desktop` 使用两行高度为 52 像素的无边框控件，检查连续移动的 49 帧是否保留绿框、亮区与遮罩，并核对边缘点击和换行后的实际截图范围。`smart_capture` 覆盖低对比度边缘、滚轮选层和嵌套图片。

## 0.2.1 截图标注

框选后只显示主工具栏。点击矩形、画笔等标注工具，展开颜色和粗细面板。三个圆点对应 1、3、6，数字框支持 1 至 16。可直接点选六种常用色，也可点击彩色加号自定义颜色。马赛克只显示大小控件。再次点击当前工具或在画面上右键即可收起面板并保留标注。

![矩形样式面板](docs/style.png)

`capture_toolbar` 验证展开与收起、重选、切换工具、悬停提示避让和绘制结果，覆盖[靠近屏幕底部](docs/brush-style.png)及[窄屏换行](docs/small-style.png)。`context_menus` 验证面板展开后数字框的右键菜单。

## 0.2.0 智能截图

按 `Ctrl+Alt+A`，把鼠标移到目标上。绿色框显示实际复制范围和像素尺寸。滚轮向上扩大、向下缩小，单击进入编辑。标题栏优先选整窗。可以直接拖动，或按住 `Shift` 暂停推荐。糯米工具箱保持可见，截图前请先收起含敏感信息的窗口。

放大镜从冻结的原图取色。方向键微调一个物理像素，确认选区前 `Ctrl+C` 复制色值并结束，确认后复制图片。画面上右键逐步退出工具或返回推荐，已有标注会保留，点“重选”才清空。`Esc` 直接取消。两项新功能默认开启，均可在“截图与隐私”单独关闭。

[选区与放大镜](docs/smart.png) · [截图与隐私](docs/privacy.png) · [测试方法与结果](docs/smart-capture-acceptance.md)

- `src/controls.cpp` 在截图时按层叠顺序记录窗口及客户区。停留后在工作线程调用 Windows UI Automation，只查询控件角色和边界。超时或窗口移动时保留已有选区。无需安装模型或浏览器插件。
- `src/regions.cpp` 在原图上抽样检测直边、验证矩形四边并寻找贯穿表格的分隔线。`src/capture.cpp` 管理层级、拖动和编辑，`src/lens.cpp` 绘制放大镜。选区按当前可见画面裁剪，不能恢复遮挡部分。无明显边界且缺少控件信息的网页、透明浮层和自绘界面可能只能选到外层。请滚轮切换或直接拖动。
- 两项新测试可用 `ctest --test-dir build -R smart_ -V` 重跑。`smart_capture` 在离屏环境验证输出与剪贴板。`smart_desktop` 需要交互式桌面，会短暂显示测试窗口，使用临时配置，保存的示例来自测试程序自身。

## 过往更新

0.1.6 放大了截图工具栏、桌宠环形菜单、贴图和工具箱的悬停提示。深绿底白字，随屏幕缩放调整大小，避开光标和截图工具栏。靠近屏幕底部时向上显示，长路径自动折行。Windows 系统托盘提示仍由系统管理。[文字提示](docs/toolbar-tip.png) · [贴图提示](docs/pin-tip.png)

马赛克改为圆形笔刷，可点涂或按住左键连续涂抹。使用工具栏的减号、加号或数字框调节大小，每次松开鼠标记为一笔。[笔刷预览](docs/mosaic-preview.png) · [实际输出](docs/mosaic-output.png)

`src/hover_tip.cpp` 处理应用内悬停提示和光标避让。`src/editor.h` 在落笔时为当前图像生成一次像素化纹理，拖动时只绘制新增的笔迹。`behavior` 对比拐角内外、预览、撤销和重做的像素。`capture_toolbar` 检查提示的屏幕位置、对比度、收起时机、笔刷光标、点涂、曲线与选区边界。两项测试均使用合成画面。

0.1.5 将截图工具栏改为浅色圆角图标栏，宽度不足时分两行显示。拖动选区周围的八个绿色控制点可以调整范围。形状和箭头旁的小箭头展开子菜单，绿色对勾完成复制，红叉取消。[选区与工具栏](docs/selection.png) · [形状菜单](docs/with-shapes.png) · [箭头菜单](docs/arrows.png) · [窄屏布局](docs/narrow.png)

工具箱的[活跃程度](docs/energy.png)、[双击动作](docs/double-click.png)和[启动场景](docs/scenes.png)下拉列表统一使用独立列表行，修复高缩放时文字堆叠的问题。[本机运行](docs/version.png)从当前程序的 Windows 版本资源读取版本号。升级时只需修改 `CMakeLists.txt` 中的项目版本，构建会生成版本资源，打包脚本根据程序产品版本命名运行包并填写使用说明。

`dropdowns` 检查真实下拉窗口的文字边界、选中行、点击结果和工具箱版本。`capture_toolbar` 检查图标与提示、窄屏换行、线宽上下限、绘图菜单、撤销与重做，并逐像素抽查椭圆及三种线条的输出。测试使用临时配置和合成画面，复制操作由测试接收，不覆盖系统剪贴板。运行这两项测试需要交互式 Windows 桌面。

0.1.4 修复了高缩放下桌宠与托盘共用的管理菜单、启动场景菜单和编辑框右键菜单中文字堆叠、截断的问题。功能名与快捷键分列显示。菜单位置避开任务栏。[修复前](docs/manage-menu-before.png) · [修复后](docs/manage-menu-after.png) · [场景子菜单](docs/scene-menu-after.png)

`src/menu.h` 统一设置菜单的字号、内边距和最小宽度。`context_menus` 测试在 Windows 交互式桌面用临时配置打开菜单，读取弹窗在屏幕上的实际像素，检查文字留白、快捷键间距、点击区域和工作区边界。它还会点击显示与隐藏桌宠，检查场景子菜单与独立入口、清空快捷键、工具箱编辑框、文字标注、颜色及线宽输入框，并验证右键仍可取消截图。测试图使用较长的快捷键，不修改用户配置。

0.1.3 修复了贴图右键菜单在高缩放环境下的文字省略与裁切。菜单根据所在屏幕设置字号和行高，贴近屏幕右侧或底部时会向内展开。[修复前](docs/pin-menu-before.png) · [修复后](docs/pin-menu-after.png)
新增的 pin_menu 测试会在 Windows 交互式桌面上打开普通贴图和靠近右下角的小贴图，检查三项文字的实际显示范围、点击区域、菜单位置、Esc 收起和点击关闭。

0.1.2 去掉了环形菜单右侧和底部的系统投影。[修复前](docs/ring-before.png) · [修复后](docs/ring-after.png)
ring_edges 测试需要交互式 Windows 桌面。它短暂显示纯色测试窗口，采集包含菜单外沿的屏幕区域，分别在白色与深蓝色背景上检查 124 和 196 像素桌宠对应的菜单边缘。测试时请勿遮挡该窗口。

0.1.1 修复了睡眠符号被窗口上边缘裁切的问题。[修复前](docs/sleep-before.png) · [修复后](docs/sleep-after.png)
新增的 sleeping_pet 测试等待真实的 60 秒空闲期，在三种桌宠尺寸、四种图像输出密度和五个呼吸相位检查两枚独立符号是否完整。全套回归约 75 秒，快速验证可执行 `ctest --test-dir build -LE visual --output-on-failure`。

## 开始使用

解压 Windows 包，双击 Mochi.exe。单击猫咪打开环形菜单，右键打开管理菜单。首次使用请在工具箱新建场景并选取多个本机程序。Ctrl + Alt + A 截图，Ctrl + Alt + P 贴图，冲突可改键。详见 [操作指南](Guide.txt)。

[场景配置](docs/settings0.png) · [桌宠与菜单](docs/settings1.png) · [截图与隐私](docs/settings2.png) · [标注工具栏](docs/capture.png) · [实测记录](docs/acceptance.md)

## 在本机重新构建

在项目根目录用 PowerShell 7 执行。当前工作区的 .local 里放有 Qt 6.8.3 的 qtbase、MinGW 13.1.0、CMake 3.30.5 和 Ninja 1.12.1。源码压缩包不包含开发工具，换电脑时请指定本地安装的相应路径。建议使用编译器、位数相同的 Qt 预编译库。

```powershell
$qt = "$PWD\.local"
$compiler = "$qt\Tools\mingw1310_64\bin"
$env:Path = "$compiler;$qt\bin;$qt;$env:Path"
$env:QT_PLUGIN_PATH = "$qt\plugins"
cmake -S . -B build -G Ninja "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
# 按改动范围选取关联测试。此处以设置和保存功能为例。
ctest --test-dir build -R '^(preferences|saving|login_preferences)$' --output-on-failure
./tools/package.ps1 -QtRoot $qt -CompilerBin $compiler
```

运行包输出到 dist/Mochi，压缩包带 SHA-256 校验文件。打包脚本不会下载资源。交付前检查目标目录内无旧版本遗留。

## 模块与测试

- src/assistant.cpp 管理托盘、全屏避让、热键以及各工具状态。新增动作时需要在 pet.cpp 注册可选项并在 Assistant::perform 中接入处理。没有加载第三方二进制插件的入口。
- src/pet.cpp 负责原生透明窗口、角色绘制与菜单。src/settings.cpp 和 profile.h 分别处理设置与本地原子写入。
- src/launcher.h 用非阻塞定时器串联启动，程序参数按 Qt 的 QProcess::splitCommand 解析。跳过逻辑对可访问的运行进程比较可执行文件完整路径。默认不通过命令解释器执行，目录使用资源管理器打开。
- src/capture.cpp、capture_toolbar.cpp、editor.h、stitch.h、floating.cpp 和 output.h 处理物理像素截图、标注工具栏、编辑、长图、贴图与剪贴板。vendor/visnip 仅包含标注及行匹配算法。参见 [第三方说明](THIRD_PARTY_NOTICES.md)。
- tests/checks.cpp 使用临时配置和离屏界面，tests/desktop.cpp 是独立桌面回归程序。后者会短暂显示测试窗口并采集真实屏幕到内存，预览图只来自程序自己的窗口。tests/network.ps1 从 .local 读取测试运行库，复制到隔离目录，可加 -BlockOutbound 在管理员会话下临时阻止三个测试副本出站。脚本通过 finally 清理创建的规则。执行前确保项目路径与上述布局一致。

## 发布边界

项目自有代码采用 [MIT 许可证](LICENSE)。Visnip 的标注与长截图匹配代码保留 [Apache 2.0 许可证](vendor/visnip/LICENSE)和[原始声明](vendor/visnip/NOTICE)。其他组件详见[第三方说明](THIRD_PARTY_NOTICES.md)。

仓库包含源码、测试、构建脚本和项目文档。开发工具、构建目录和运行包保留在本机。分发运行包前需复核 Qt 动态库和随附组件的许可、对应源码及通知。
