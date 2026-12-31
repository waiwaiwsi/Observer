# Observer 开发交接｜W4-5u

## 接手顺序

1. 用户已叫停自主开发，定时续接已删除。此次授权将此前未上传的项目文件同步至 GitHub。未经用户新指示，不恢复自主开发。
2. 代码工作区 `C:\Users\1vvx\Documents\ChatGPT\观察者`，交付目录 `D:\观察者项目`，工具链 `D:\ObserverEnv`。两处项目根目录均非 Git 工作树。工作区 `local-checkpoints` 是从 W4-4e 开始仅保存改动文件的离线 Git 仓库。用 git log 查看最新本地提交。保护用户正在运行的窗口、原始存档、他方文件。只维护 Codex 源码、测试与 docs/codex。修改前后核对两处文件哈希。
3. 核对 [GitHub 主分支](https://github.com/waiwaiwsi/Observer/tree/main) 与 [开发分支](https://github.com/waiwaiwsi/Observer/tree/codex/observer-implementation-plan)。开发分支以 bc18f40 为基线，[70ec1c1](https://github.com/waiwaiwsi/Observer/commit/70ec1c1b50597b482354008186f8bf5e3ffce3b1) 汇总 25 个离线提交（9e9b1ad 至 f2407f0）的 71 个文件。历史报告中的仅本地状态以此为准。构建目录及存档留在本机。每阶段保留独立构建、原始测试日志和报告，并同步本文件。
4. 先读 [当前试用指南与范围](planet/w4-scope.md)、[本轮报告](planet/ui-w45u.md)、[计划书](https://github.com/waiwaiwsi/Observer/blob/aab3b1361fdbb9c481a5d8d62f52746efdc9ac89/docs/chatgpt/planet-development-plan.md)、[dot 增量审查](https://github.com/waiwaiwsi/Observer/blob/aab3b1361fdbb9c481a5d8d62f52746efdc9ac89/docs/dot/planet/ui-d-w44-w45-incremental-review.md) 和 [GPT C 验收](https://github.com/waiwaiwsi/Observer/blob/bc18f40e8b9833454ad732ddd76e6365dc37b569/docs/chatgpt/ui-rebuild-c-acceptance.md)。历史阶段、报告入口和阻塞经过见 [D1 至 W4-4h](HANDOFF-through-w44h.md)。

## 当前交付与约束

- Windows 入口 `D:\观察者项目\build-ui-w45u\src\planet\observer_viewer.exe`。同目录 observer_planet.exe 为命令行版。不同版本按各自程序目录查找存档，勿自动迁移或覆盖。工作区运行 `cmake --build build -j 4`、`ctest --test-dir build --output-on-failure`。耗时实验分开运行。
- 用户界面要求优先。顶栏“世界操作”和“帮助”使用展开菜单，说明悬停一秒显示。图层按钮无重复提示，地图读数保留一秒预览。独立进阶入口，氮气柱压仅进阶。两种模式共享同一模拟状态。研究工具详见 [D6](planet/ui-d6.md)、[逐边历史](planet/ui-w44g.md)、[导出保护](planet/ui-w44h.md)。
- 无生命星球，不添加未验证物性，不伪造缺失数据，不静默删除历史。真实设备交互、长时间稳定、异常中断、GPU 归因等仍有缺口，未宣称 D、W4 或首版最终验收。
- 最新本地 [W4-5o 基线复测与验收矩阵](planet/ui-w45o.md)，沿用 W4-5n 窗口程序（本地 e03d151）。四预设 24 轮终态对照通过。[W4-5p](planet/ui-w45p.md) 已加入并发存档冲突处理及临时文件清理，本地 bfc30ae。[W4-5q](planet/ui-w45q.md) 近满档读入和保存提速，五个旧测试档重新写出字节一致。本地 d81ad62。[W4-5r](planet/ui-w45r.md) 优化 W2 检查点，四预设自定义参数旧档续跑与对照完全相同。本地 f021789。[W4-5s](planet/ui-w45s.md) 56/56，独立写入进程中断后恢复，未模拟断电。本地 d7716a9。[W4-5t](planet/ui-w45t.md) 57/57，自定义星球初始存档、图形载入、隔离保存与示例已接入。本地 5387825。[W4-5u](planet/ui-w45u.md) 57/57，世界操作可核对初始参数和锁定项。待审查事项包括跨世界文件区分及手动保存交互。
