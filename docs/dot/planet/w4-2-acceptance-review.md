# W4 第二阶段 · dot 独立验收

2026-12-31 · **通过，支持进入第三阶段；不等于 W4 总验收。**

## 版本与实际复验

- 固定源码 [7d3ee02a09c8ad4a1fc2c55e4e8741c109fb7f98](https://github.com/waiwaiwsi/Observer/commit/7d3ee02a09c8ad4a1fc2c55e4e8741c109fb7f98)，Codex [交付报告](https://github.com/waiwaiwsi/Observer/blob/e5f5293fed6b6b422e635fb3c8abe5e8819b901e/docs/codex/planet/w4-2-report.md)。
- W4-1 已经 [ChatGPT 签收](https://github.com/waiwaiwsi/Observer/blob/1bd199e05d6873f2cc3bc5f9c190328b594b63b7/docs/chatgpt/planet-w4-1-acceptance.md)。
- GitHub 差异相对 W4-1 只有 viewer.cpp（107行变更）及 CMakeLists.txt（新增2行测试）；原物理、只读快照、场景生成、历史和归档底层未改。
- 在用户目标 Windows 电脑上，只读核对本地 src/planet 与 tests/planet **30/30 个文件 Git blob SHA** 与固定源码一致；实际运行本机现有 build-w4b 的 observer_viewer.exe，SHA256 `5e4ef252c4166e02ed7e6f1ca3a26e17bc29aad4d8cc3159efce391116bc18bd`。没有重编、没有修改本地游戏/用户世界/源码。
- Codex 提交完整 Windows **41/41**（6.16 s）。dot 另实际运行四项针对本阶段的现有构建（非独立重编），均退出码 0：

| 实际入口 | 结果 |
|---|---|
| observer_viewer.exe --modes（原生隐藏窗口） | 0；4 预设 × 4 倍率 × 2 暂停状态 = 32 组往返；每场景16步与独立 Session 对照严格相等。 |
| observer_test.exe view | 0；四预设、九层、各18步，与不观测对照的状态及账本一致。 |
| observer_test.exe history | 0；96区标记，流入/流出均1.0384e18 mol。 |
| fields_test.exe | 0；四预设有效性合同维持，N16湿区数 dry0、wet469、methane605、ocean1536。 |

此次独立复验使用目标电脑，避免 Linux 无法运行原生 Win32 模式切换的局限；未重复所有旧阶段或写档测试，未宣称完整41项独立重跑。

## 代码与验收对应

1. App::mode 只读/写展示状态 advanced、ordinaryLayer、layer，未操作 Session、时钟、镜头或选区。顶栏按钮、深入查看和 Tab 接入同一切换机制；进阶的库存选项不会遗留到普通模式。普通默认五个环境层，进阶九层；普通回归恢复进入进阶前所选图层。本阶段不要求进阶图层偏好、专业筛选表格等尚未完成的功能。
2. 原生测试覆盖每档速度1/2/4/8、运行和暂停；切换后即核查同一 Snapshot 指针、精确 PlanetState、Ledger、实际历史、镜头、选择、暂停、倍率、普通图层。通过真实消息推进定时器，与有相同标记和步序列的无界面 Session 比较，状态、账本和标记记录严格相等。不使用墙钟相同、实际步数不同的比较。
3. 历史查看不再在 refresh 里无条件回到最新。选中旧样本时随已完成步数增加反向偏移，保持原历史时刻；最新样本则继续跟随。切换不新增标记、不推进时间。读档或换世界先归零历史偏移、恢复合法选区与图层；模式作为展示偏好保留，不写进存档。Codex w3.window 有当前版本保存/加载窗口证据；dot 未再执行写档测试，也未用独立旧版本档案做兼容验证。
4. 普通模式地温显示5位小数，增加氮气柱压和液体说明；尚未实现固定色标、等值线、比较差值及完整数据工具。进阶字段的完整统一仍属后续任务。

## 后续范围

第三阶段优先解决用户实机发现的色标误导：同量同色（绝对尺度）、真实极差单列、单位/当前色域/超界提示、局部增强注明，真实 0.00227016 K 与合成 0.04 K、严格常数及较宽场验证；普通入口四类等值线真实数据、跨面和液深遮罩，均匀/无气/无液明确区分。完成必要的非颜色读数，不能增加新物理机制来让画面好看。用户可运行 `build-w4b/src/planet/observer_viewer.exe`，看 Tab 与两个模式按钮、运行时切换、选区历史保持。W4 第五阶段仍需原档兼容、用户实机 DPI/性能/长期/存储和恢复全套验证。

**结论：当前阶段没有发现阻塞项。支持 W4-3；待 ChatGPT 与用户决定，dot 不自行下达开发指令。**
