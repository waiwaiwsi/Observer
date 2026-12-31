# Observer W3 · dot 独立验收报告

2026-12-31（北京时间）。**结论：W3 在已声明的观测、交互、区域聚合历史和版本化完整世界存档范围内有条件通过；支持 GPT 签收及用户实机图形复验后按原计划进入 W4。** 本次未修改源码，不启动 W4，不宣称已经实现完整生态或跨平台一致性。

## 1. 固定版本与范围

- [正式开发计划 §5](https://github.com/waiwaiwsi/Observer/blob/b9a078b7567e4ac66e4e01e4fded3d1fc79464f6/docs/chatgpt/planet-development-plan.md)、[P3 架构](p3-architecture.md)、[P4 工程](p4-engineering.md)、[W2 独立验收](w2-acceptance-review.md)。
- W3 固定源码 [ebc36c0c1021df3d7d65628feb864de315d62571](https://github.com/waiwaiwsi/Observer/commit/ebc36c0c1021df3d7d65628feb864de315d62571)；报告提交 [c328781a3b8ae3e8883af7abc2718f2b451a3f6b](https://github.com/waiwaiwsi/Observer/commit/c328781a3b8ae3e8883af7abc2718f2b451a3f6b) 只新增报告、测试日志。W3 对比 W2 仅修改自有星球模块、测试、文档；没有改动物性、M0/M1 旧科研规则或阴性结论。
- [Codex 自验](https://github.com/waiwaiwsi/Observer/blob/c328781a3b8ae3e8883af7abc2718f2b451a3f6b/docs/codex/planet/w3-report.md) 与 [原始日志](https://github.com/waiwaiwsi/Observer/blob/c328781a3b8ae3e8883af7abc2718f2b451a3f6b/docs/codex/planet/w3-tests.txt)：Windows Release 39/39，5.18 秒，包含真实 Win32 隐藏窗口 preview 事件测试。该 Windows 证据是 Codex 实测报告；本次 dot 在 Linux 独立复验可移植核心和渲染算法，未亲自运行 Win32 窗口或实际用户 DPI/交互。用户本人 W2 已实机通过，不等于 W3 已经用户实机复验。

## 2. 独立构建及测试结果

dot Linux 云电脑克隆并检出固定源码，GCC 14.2.0、C++20、-O3 -DNDEBUG -Wall -Wextra -Wpedantic；没有 CMake，按原 CMake 目标与参数直接编译执行。

```bash
for f in mesh config world sun environment matter checkpoint observer archive globe; do
  g++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Isrc/planet -c src/planet/$f.cpp -o $f.o
done
ar rcs libplanet.a mesh.o config.o world.o sun.o environment.o matter.o checkpoint.o
ar rcs libobserve.a observer.o archive.o globe.o
g++ -std=c++20 -O3 -DNDEBUG -Isrc/planet tests/planet/observer.cpp libobserve.a libplanet.a -o observer_test
# observer_test view/archive/history；旧测试按 CMake 源文件、命令逐一编译运行
```

**独立可移植测试 38/38：W3 的 3/3（view/archive/history），旧 35/35 回归全部通过。** 第 39 项 Win32 专属 `w3.window` 在 Linux 不编译，采用 Codex Windows 39/39 日志及源码核查为证据，不冒称独立 Windows 39/39。旧 space.hpp:181 GCC maybe-uninitialized 警告仍存在且文件未更改；未证明为 UB。未系统测量 W4 资源和性能。

| W3 正式标准 | 结论 | 核查依据 |
|---|---|---|
| 读取一致快照、不改变物理 | 通过 | Snapshot 是独立复制的 shared_ptr<const Snapshot>；4 预设 N12 9层、18步与无显示对照状态账本逐位相等；旧快照不变化。 |
| 球面旋转、缩放、选区、九图层、时钟和控制 | 通过（算法、Windows 自验） | 位图实际由网格/模型数据计算，RegionId 一致；Codex Win32 preview 消息涵盖鼠标拖动、缩放、选区、暂停、单步、倍率、图层、标记、保存恢复及历史翻页，退出码0。未验证用户本机所有 DPI 或系统打开对话框。 |
| 材料历史、标记、查询 | 通过（区域级） | N4 全96区晚标、本地净流与库存差相符，起始样本无历史回填；独立扩大 N64 验证，见下。 |
| 完整版本化存档、往返续算 | 通过（同版本/声明复现边界） | Config、真实静态列、动态物质焓和账本、时间、暂停速度、标记记录保存；生成器重建静态几何并逐项校验，四场景分段与连续一致；没有实际 RNG/事件则明确记录 no-rng/no-events。 |
| 中断与损坏回退 | 通过（真实进程强退和损坏模拟） | Windows Codex 强退日志和 Linux 独立真实 SIGKILL 试验；已发布旧代不覆盖；截断/破损/未发布文件可识别和回退，不等同实物断电或硬件故障保证。 |
| 科学显示与不支持状态 | 通过（诊断层） | 温度使用 Environment::read()，不是错用 H/C；液深用实际液相、phase 用真实固液汽份额，痕量低于1cm等效厚度降着色；封闭汽不画云，无气层明确，无生命轨迹。 |
| 旧科研规则回归 | 通过 | 全35旧测试独立通过，并核查 W3 的 EdgeFlow 仅记录此前真实发生的内部边通量，不新增物理行为。 |

## 3. 不依赖 Codex 现有测试的独立补证

### 3.1 N64 真实图层及全网格历史

独立编写临时审计程序链接 ebc36c0 的原始库（未修改仓库）：
- wet N64 的 24,576 个区域全部在初态标记，逐区域中心拾取校验。
- 观察 Session 有标记和九个渲染图层、无标记的对照 Session 按同一物理步推进，状态及 Ledger 严格相同；冻结的初态快照仍为 t=0。
- 对所有 49,152 内部/接缝共享边，逐端比对真实记录流入/流出，方向与对端完全相符；每区库存差减真实流入加流出的最大相对误差 2.40451×10⁻¹⁶，全局转移约 3.36178×10¹⁹ mol，进出总量等同内部 movedMol。
- 实际通过原 render() 产生 N64 地形、地表温度、封闭相态的 401×401 RGB 图像并检查，三图层有明显不同的真实场分布。每个图层使用对应 Snapshot 字段；不主张具备真实照片级建模、光照渲染或天气。
- 保存 49,152 条观测记录后恢复，再推进一步；历史、物理状态、账本与不间断对照严格相同。

### 3.2 实际进程中断

在 Linux 临时目录独立启动写档进程：
1. 第1代保存 600 s 与 2 条样本。
2. 准备第2代，计算更大的标记历史并写入 .part/payload。
3. 监测到正在写入的 staged payload 已有 1,048,576 字节时，SIGKILL 目标进程（退出 −9）。第2代正式 .obs 未出现。
4. 重新进程调用 Session::latest：恢复第1代 t=600 s、2 条样本，成功退出。

该证据与 Windows 已记录的实际杀进程试验一致，但未实际断电。Linux 发布用文件 fsync、同路径硬链接不覆盖、目录 fsync；Windows 使用 FlushFileBuffers 与 MoveFileExW WRITE_THROUGH，且不覆盖旧代文件。FNV-1a 校验意外损坏，不是密码学防篡改。磁盘/文件系统灾难仍须备份。

### 3.3 容量耗尽不破坏历史

从 N64 全区域标记世界恢复持续生成记录；达到 245,760 条（下一步整批 24,576 条将超过 250,000 上限）再次请求步进被 length_error 拒绝。**全部历史、物理状态、Ledger、计数均保持完全不变，无静默丢弃。** 记录上限与拒绝语义符合当前有限容量透明的要求，但不是最终无限历史系统。

## 4. W3 支持边界与建议（非阻塞）

1. **可视化是科研诊断工具。** 当前为 Win32/GDI CPU 栅格投影，不是三维网格高低起伏、物理光照或真实大气散射。球外背景光晕是装饰，与模型大气无关，在干岩世界也出现；建议后续视觉打磨标注或去掉此光晕，避免被误认为有气层。等深色标显示纯色时应保留数值标尺；零液体不应靠颜色误读为海洋。W2 气液封闭代理、无云雨/行星化学的显示边界已标清。
2. 核心与 Win32 展示已分离，Snapshot 可供未来另写桌面或网页适配器。**当前并没有网页端、完整外部稳定 API、GPU 渲染器或异步后台**；本轮不要求提前实现。模拟和绘制同一 UI 线程串行，用户可能感觉加速时卡顿，实际吞吐、FPS/帧时间、CPU/RAM/磁盘增量及较长运行稳定性交 W4 实测。
3. 完整存档保存实际静态/动态列，几何依固定版本重建并检查；跨构建、跨 OS 浮点逐位兼容不保证。默认不自动恢复，未显式保存进度可能丢失。不要把多个 preset 存档的相同 RegionId 当宇宙范围唯一身份。旧代不自动清理；需定期备份并在 W4 量化多代文件成本。
4. 标记对象目前是固定区域，不是粒子或生命个体，不存在的微观历史不应伪造；250000 记录是透明的首版容量保护，不可默默删除历史。后续大规模永久追踪需独立存储与索引设计。
5. 实机人工体验建议运行 `build-w3/src/planet/observer_viewer.exe`，在默认湿润世界检查拖动、缩放、温度/相态图层切换、选区和标记、单步、倍速、暂停、保存、关闭再打开档案。W3 的科学及工程核心已通过，不需要为真实气候、完整生命历史、视觉美化或未来网页化返工。

**dot 最终建议：W3 有条件通过。Windows 保存/交互自动化来自 Codex 实测，用户人工图形复验和 GPT 签收完成后进入 W4；W4 专注端到端性能、稳定性、存储增长及正式交付，不捏造尚未测量的真实硬件性能。**
