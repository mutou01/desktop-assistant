# 糯米桌面助手的第三方组件

1. Visnip Desktop，Copyright 2026 The Visnip Authors。仅复制了未修改的 AnnotationModel 和 LongCaptureMatch 的 .h 和 .cpp，来自 [上游提交 33b3e0e](https://github.com/babadaren/visnip.desktop/tree/33b3e0e26371d855bc9366ba05dffa45ae464ae9/src/core)，适用 Apache License 2.0。原始声明与许可证在源码 vendor/visnip 和运行包 licenses 中。未采用上游品牌、图标、网络服务或模型。
2. Qt 6.8.3 开源版本，使用 QtCore、QtGui、QtWidgets、Windows 平台插件、ICO 和 JPEG 图像插件，均为可替换的动态库。测试另使用 QtTest。随附 LGPL 3.0 和 GPL 3.0 文本。可用兼容版本替换这些库，允许为调试所修改的库而进行逆向工程。[对应 Qt Base 源码](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.zip)。Qt 附带组件另见 [Qt Base 归属声明](https://doc.qt.io/qt-6.8/qtcore-attribution.html) 和 [Qt GUI 归属声明](https://doc.qt.io/qt-6.8/qtgui-attribution.html)。
3. MinGW-w64 GCC 13.1.0 的 libgcc、libstdc++ 和 winpthreads 来自 Qt 官方 Windows 工具链。附带 GCC Runtime Library Exception 3.1、GPL 3.0 和 winpthreads 许可文本。
4. 菜单图标使用操作系统已有 Segoe MDL2 Assets 字体，未打包字体文件。默认猫咪由本项目绘制。

正式对外发布前请根据实际分发包复核第三方声明和相应源码提供方式。本地构建未上传至公开仓库。
