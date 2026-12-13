# 构建、验证与交付 · 设计规范与验收

[模块索引](../README.md) · [现有设计](README.md)

## 交付前看什么

1. 改版本时重建 EXE，比较其产品版本、侧栏和设置页。下拉及版本可选 [dropdown.cpp](../../tests/dropdown.cpp) 的 `dropdowns`。先确认本机运行的是哪一份程序，避免用旧进程判断新构建。
2. [tools/package.ps1](../../tools/package.ps1) 从 `build/Mochi.exe` 和指定的 Qt、MinGW 目录复制运行文件到 `dist/Mochi`。打包前检查旧文件残留和运行中进程。脚本会覆盖同名输出，不能假定目录已清空。
3. [tests/package.ps1](../../tests/package.ps1) 校验版本、指南首行、必要 DLL、插件和许可文件，排查开发测试库、网络组件、模型、配置与截图等文件。它在隔离开发环境变量后执行 `Mochi.exe --check`，超时为 12 秒。独立调用宜用单独的 PowerShell 进程，避免改动当前终端的路径。
4. 打包脚本生成 `dist/Mochi-<版本>-win-x64.zip` 和 `.sha256`。交付时用 `Get-FileHash -Algorithm SHA256` 比对，再解压到新目录执行独立启动检查。源码包需要单独准备，排除 `.local`、`build`、`dist` 和用户数据。

## 离线与许可边界

[network.ps1](../../tests/network.ps1) 供需要检查出站行为时使用，依赖本机工具和运行包。`-BlockOutbound` 需要管理员权限，会临时增加防火墙规则并在 `finally` 清理。历史[正常记录](../normal-endpoints.txt)和[阻断记录](../blocked-endpoints.txt)仅代表当次观察，不能证明未来版本或用户启动的其他软件没有网络行为。

项目自有代码使用 [MIT](../../LICENSE)。Visnip 只引入标注模型与长图匹配算法，保留 [Apache 2.0](../../vendor/visnip/LICENSE) 和 [NOTICE](../../vendor/visnip/NOTICE)。调整依赖同步核对[第三方声明](../../THIRD_PARTY_NOTICES.md)、运行包内许可和 Qt 动态库对应源码要求。仓库中不提交开发工具和本地运行包。
