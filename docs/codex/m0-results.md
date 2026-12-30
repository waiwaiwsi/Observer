# Observer M0 · 规则、收支与观察器验收

2026-12-31 · Codex · [最终计划](final-implementation-plan.md) M0 审核交付

**本机干净构建通过 7/7。** 证明范围是指定人工模型的局部可达性、账目、抽样与人工记录检查。未运行空间模拟、P/N 或 U，未获得自主复制、自我维持或生命起源证据。暂停等待用户审核。

## 复验

Windows x64，[独立工具链](environment-setup.md)，Clang 23.1.8、CMake/CTest 4.5.2、Ninja 1.13.2，单线程 CPU，无额外依赖。在 cmd 中激活环境后回到检出的仓库根目录，例如本机使用以下命令。

```bat
call D:\ObserverEnv\activate.cmd
cd /d D:\观察者项目
cmake -S . -B build-m0-clean -DCMAKE_BUILD_TYPE=Release
cmake --build build-m0-clean
cd build-m0-clean
ctest --output-on-failure
observer_m0.exe all
```

可将 all 换成下方任一测试名。replay 在当前构建目录写入并覆盖 m0.trace，复验时使用独立构建目录。日志首行给出版本、初始单元数、种子和事件数，后续为驱动开关、累计时间、事件编号、两个 ID、速率、入热、外功。下面是实际测试输出，略去本地路径。

## 规则冻结版 M0v1

[内核](../../src/m0.hpp)中 ID 为固定槽位 0 至 n−1，偶数 X、奇数 Y，初态无键无活化。2–8 单元固定体积封闭盒，无跨区通道，在途库存与物质携能通量恒为零。每个单元有一个入端、一个出端和一个弱位点。允许错配、环和非模板连接，不允许自连。弱接触与骨架可并存。单位能量取 kBT ln 2，时间为人工单位，以下速率按每个合格事件计，不外推到其他体积。

| 编号与通道 | 条件和结果 | 速率 | 入热 Q | 外功 W |
| --- | --- | ---: | ---: | ---: |
| 0 热活化 | 出端空闲且未活化 → 活化 | 1 | +1 | 0 |
| 1 失活 | 活化 → 空闲 | 2 | −1 | 0 |
| 2 外驱 | 仅开驱动，空闲 → 活化 | 3 | −1 | +2 |
| 3 连接 | 活化出端 i 与空入端 j 结合，消耗活化 | 4 | −2 | 0 |
| 4 断键 | 解开 i→j，恢复 i 的活化态 | 1 | +2 | 0 |
| 5 弱结合 | 两空弱位点，异类 h=2，同类 h=1 | 2^h | −h | 0 |
| 6 解离 | 弱位点复用 | 1 | +h | 0 |

驱动是外部强制输入，逆向松弛走失活通道。逐事件独立从图求 U = 活化数 − 强键数 − 各弱键 h 之和，核对 ΔU = Q + W 和累计值。热浴与外驱分账。无驱动时每条边的正逆速率比须为 2^(−ΔU)。[Gillespie 直接抽样](https://pubs.acs.org/doi/10.1021/j100540a008)使用 mt19937_64，按总速率抽等待时间，另抽通道。

```text
空闲 ⇄ 活化 ⇄ 出端已结合
空闲 → 活化（外驱可选）
两弱位点空闲 ⇄ 弱结合
三态抽样参照 0 ⇄ 1 ⇄ 2 ⇄ 0（独立于人工盒）
```

## 结果与边界

- graph 从空图遍历 2、3、4 单元全部可达状态和有向边，逐边验证逆操作及详细平衡。另走 0→1 成键、断开、0→2 再结合与弱位点复用路径。更大图未穷举。**重要限制**：当前混合模型中弱结合不改变强键通道速率，因而这些结果不能支持模板促进成键的主张。
- balance 分别抽 20 万步，竞争率 1 和 3 时理论均值 0.25、快通道概率 0.75，绝对容差 0.004 和 0.006。两态和三态权重分别为 1:2、1:2:4，以驻留时间估计，绝对偏差限 0.01，边净流绝对值限 0.015。容差为固定种子回归标准，非跨世界置信区间。
- drive 在 8 单元盒依次关闭、开启、关闭驱动，每段 2 万事件。外功只在中段增加。边逐一检查，组分由不可改变的 ID 奇偶性保证。
- replay 连续与观察运行逐事件比对，重读 1 万条日志后再核对 1 万事件，注入的热量错误准确定位到零基第 42 条。仅验证同版本同平台，不保证跨平台浮点逐位一致。
- [观察器](../../src/history.hpp)与[测试样本](../../tests/m0.cpp)独立于混合盒。detector 检查分叉和两段传递，排除已有同形、折回、裂解、短暂解离、无接触热点、镜像和单点重复。时间、最小间距及接触由人工样本提供。共享热点若也存在偶然多点接触，仍可能产生候选，因果判定须另做干预。history 在转移后拒绝旧持有人重复转出，灭绝后重载、晚标、再次重载，材料去向与后代查询分离。该检查仅覆盖观察器快照和已知事件，不包含真实空间检测或生产归档。
- references 用[气相乙酸二聚数据](https://www.mdpi.com/1420-3049/25/9/2150)的舍入焓熵在 298.15 K 重算自由能，与 −4480 ± 120 cal/mol 比较。以 1 atm 为标准压，单体分压 10 Pa 是换算算例。另按[合成异二聚体研究图 7](https://pmc.ncbi.nlm.nih.gov/articles/PMC11632402/)中模板类似物的经验式 v/v₀ = 1 + 59√c（c 按 mol/L）检查非零背景和次线性增量，浓度四倍时增量两倍。该趋势与产物抑制相容。仅复核发表关系，未拟合原始曲线或独立确认抑制机制，未用文献参数标定 X/Y。

## 干净构建实录

```text
    Start 1: m0.graph
1/7 Test #1: m0.graph .........................   Passed    0.06 sec
    Start 2: m0.balance
2/7 Test #2: m0.balance .......................   Passed    0.05 sec
    Start 3: m0.drive
3/7 Test #3: m0.drive .........................   Passed    0.13 sec
    Start 4: m0.replay
4/7 Test #4: m0.replay ........................   Passed    0.24 sec
    Start 5: m0.detector
5/7 Test #5: m0.detector ......................   Passed    0.01 sec
    Start 6: m0.history
6/7 Test #6: m0.history .......................   Passed    0.02 sec
    Start 7: m0.references
7/7 Test #7: m0.references ....................   Passed    0.01 sec

100% tests passed out of 7

Total Test time (real) =   0.53 sec
[balance] seed=20261231
wait=0.248633 fast=0.749285
2 state=0 occupancy=0.333763 forward=100000 reverse=100000 net=0
2 state=1 occupancy=0.666237 forward=100000 reverse=100000 net=0
3 state=0 occupancy=0.142182 forward=33381 reverse=33445 net=-0.00109337
3 state=1 occupancy=0.285659 forward=33213 reverse=33278 net=-0.00111046
3 state=2 occupancy=0.572159 forward=33309 reverse=33374 net=-0.00111046
[detector] seed=20261231
fork=1 negatives=7 false_edges=0
[drive] seed=20261231
on=0 pumps=0 U=-9 Q=-9 W=0
on=1 pumps=1262 U=-12 Q=-2536 W=2524
on=0 pumps=0 U=-12 Q=-2536 W=2524
[graph] seed=20261231
n=2 reachable=18 directed=66
n=3 reachable=208 directed=1200
n=4 reachable=3770 directed=31448
[history] seed=20261231
p:A->B ancestry:A->C->D extinct=C,D
[references] seed=20261231
acetic acid dG(cal/mol)=-4487.71 K=1947.66 pD(Pa)=1.9222
DA relative rates 0,5,10,20 mM: 1 5.17193 6.9 9.34386 
[replay] seed=20261231
saved=10000 bytes=334269 continued=10000 tamper=#42
```

本次未生成 M1 空间内核或执行后续实验。以上交付供用户决定是否进入 M1。
