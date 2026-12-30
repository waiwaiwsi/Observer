# Observer · 观察者

**在一颗没有生命的星球上标记一颗粒子。很久以后，回来看它去了哪里。**

Observer 是一个计划在个人电脑上长期运行的演化模拟器。玩家设定星球的起点，随后观察物质如何组合、生命能否出现、一个祖先能分化出多少种后代，以及哪些分支最后灭绝了。

目前处于需求整理和技术调研阶段。仓库暂时只有说明文档。能否在同一套模拟规则下，从无生命物质一路演化出具有可遗传差异的多个物种，仍是开放问题。

## 我们想做什么

### 1. 创建一颗没有生命的星球

保留三种预设，**每种预设的数值都随机生成**。预设只影响初始条件，开始运行后共用同一套规则。

| 预设 | 初始条件的倾向 |
| --- | --- |
| 原始星球 | 温度较高，地质活动较剧烈，环境变化较快 |
| 成熟星球 | 地质和气候相对稳定，仍可能寒冷、干燥或不适合生命 |
| 随机星球 | 在更宽的范围内生成彼此相容的参数 |

玩家可以调整恒星、轨道、周围行星和卫星、星球质量与大小、自转、大气、水量、温度及元素分布。支持重新随机、锁定部分参数、手动调整和保存世界种子，以便复现同一起点。

### 2. 让世界自行演化

星球诞生时已有的物质应直接存在。例如，有水的星球开局就有水分子。另一颗星球开局可能只有氢、氧等原料，后来能否形成水取决于环境和模拟规则。已有物质也能分解、重新组合。玩家无需在原子、分子和大块物质之间选一种开局。

以现实物理化学为参考，允许简化计算。日照、闪电、火山、降雨和地质变化可以影响物质组合。不要用一次闪电、一个倒计时或一次概率抽签直接生成生命。

允许长期没有生命、出现多个独立起源、某一支灭绝，甚至整个生态系统消失。若生命出现，希望看到身体结构、感知、运动、取食方式及物种间关系随世代变化。不给物种预排升级路线。**项目聚焦生命与生态，不做国家、文明或科技树。**

### 3. 从一颗粒子追到一整条谱系

这是最重要的交互。玩家可以随时选中粒子、结构、生命个体或物种，命名或着色。多个标记可以同时存在，保存、重载和回放后仍能找到它们。所有后代分支都应保留可追溯关系，包括已经灭绝的分支。

| 追踪方式 | 想知道什么 |
| --- | --- |
| 物质去向 | 这颗粒子曾进入哪些结构，何时离开，现在在哪里？ |
| 个体与谱系 | 这个个体留下了哪些后代，何时分支，哪些后代仍然存活？ |
| 关联查询 | 哪些个体曾包含这颗粒子？分别展开它们的后代，会看到什么？ |

例如，粒子 P 先被 A 吸收，后来离开 A 进入 B。与此同时，A 留下后代 C。玩家应能看到 P 现在位于 B，也能沿 A 的谱系找到 C。即使 C 没有继承 P，它仍是 A 的后代。B 仅仅吸收过 P，不能据此判定它与 A 有亲缘关系。

### 4. 观察和回看

- 从星球全景进入地表生态和微观世界，点开个体查看形态、栖息地和祖先。
- 拖动时间轴，回看第一次出现、分化、迁徙和灭绝等关键事件。对比祖先和后代的外形。
- 通过动态演化树和分布地图查看标记分支。分别统计历史累计物种、现存物种和灭绝物种，说明使用了什么分类标准。
- 支持暂停、加速、存档和后台运行。镜头位置、标记和物种命名都不应改变演化结果。

## 已讨论的技术方向

近期优先考虑小型二维微观世界，先了解局部规则能产生什么现象，再决定怎样接入整颗星球。此前的界面小样使用预设历史，只表达交互意图。

讨论过的候选思路包括用区域数据表示宏观环境、用局部粒子表示细节、只计算邻近对象的短程作用、分开记录物质流转和生物亲缘、结合快照与事件记录回放。CPU、GPU、编程语言、引擎和模型精度均待评估。尚未决定基于任何一个现有项目二次开发。

## 已知参考项目

下列链接来自前期讨论。各项目的初始条件和目标不同，不能把它们分别展示的现象合并成已经实现的完整演化过程。表中记录的是可借鉴之处，未逐项独立复现。

### 物质、粒子与复制现象

| 项目与原始资料 | 值得关注的地方 | 适用边界 |
| --- | --- | --- |
| [PPS 论文](https://pmc.ncbi.nlm.nih.gov/articles/PMC5346932/) · [开源实现](https://github.com/fzipp/pps) · [作者演示](https://www.youtube.com/watch?v=makaJpLvbow) | 相同粒子根据邻居的数量和方位转向，出现聚集、维持和分裂现象 | 类似细胞的形状和分裂，单独看不足以证明存在可遗传的差异 |
| [Computational Life 论文](https://arxiv.org/abs/2406.19108) · [cuBFF 源码](https://github.com/paradigms-of-intelligence/cubff) · [后续研究](https://arxiv.org/abs/2607.01483) | 随机程序相互作用后可出现自我复制。后续研究区分了复制者首次出现与大规模扩散 | 研究对象为数字程序，不能直接外推到真实分子 |
| [Particle Life 源码](https://github.com/tom-mohr/particle-life) · [物理计算文件](https://github.com/tom-mohr/particle-life/blob/main/src/main/java/com/particle_life/Physics.java) · [作者讲解](https://www.youtube.com/watch?v=scvuli-zcRc) | 粒子作用、空间分区和邻域计算 | 适合研究粒子运动和效率，外形复杂不能证明生命出现 |
| [LAMMPS / ReaxFF](https://docs.lammps.org/latest/pair_reaxff.html) · [分子识别](https://docs.lammps.org/latest/fix_reaxff_species.html) | 研究如何从成键关系识别物质变化 | 需要适用的参数，整颗行星逐原子计算不在当前目标内 |

### 生物形态、生态和谱系

| 项目与原始资料 | 值得关注的地方 | 适用边界 |
| --- | --- | --- |
| [ProtoEvo](https://github.com/DylanCope/ProtoEvo) · [技术视频](https://www.youtube.com/watch?v=fPM5_c-4uww) | 细胞连接、通信和分工，观察多细胞形态如何变化 | 开局已有能生存和繁殖的数字细胞 |
| [The Life Engine](https://github.com/MaxRobinsonTheGreat/LifeEngine) · [在线体验](https://thelifeengine.net/) | 用增加、删除或改变方格细胞表现身体变化 | 细胞类型和繁殖规则由作者提供 |
| [ALIEN](https://github.com/chrxh/alien) · [演化文档](https://github.com/chrxh/alien/blob/develop/resources/docs/evolution.md) · [演示](https://www.bilibili.com/video/BV1DxGQ68Eb3/) | GPU 粒子模拟、柔性身体、感知控制和生态竞争 | 典型演示已有种子细胞、基因组和建造机制 |
| [Biosim4](https://github.com/davidrmiller/biosim4) · [作者视频](https://www.youtube.com/watch?v=N3tRFayqVtk) | 由数字基因描述小型神经网络，观察行为改变 | 实验使用指定的筛选条件 |
| [Primordial-Sim](https://github.com/jkh2/Primordial-Sim) | 从共同祖先划分分支、绘制实时家族树、按种子重放 | 物种阈值可能改变互动规则，需要区分统计与模拟 |
| [The Bibites 开发日志](https://thebibites.itch.io/the-bibites/devlog/809631/the-bibites-060-organs-and-science) | 谱系树、种群数量、迁徙与历史压缩 | 旧物种可能被合并，需额外考虑标记分支的长期保留 |
| [Thrive / Auto-Evo](https://github.com/Revolutionary-Games/Thrive/blob/master/doc/auto_evo.md) | 按区域和生态位估算竞争，降低全局计算负担 | 内置评分与定向变异策略会影响结果 |

### 星球与观察界面

| 项目 | 参考内容 |
| --- | --- |
| [Gaia Maker](https://github.com/garkimasera/gaia-maker) | 温度、大气、辐射、生物量与碳循环等宏观环境数据 |
| [Planetary Life](https://store.steampowered.com/app/2471970/Planetary_Life/?l=schinese) | 3D 星球、气候与地表视角 |
| [The Sapling](https://store.steampowered.com/app/997380/The_Sapling/) | 生物外观和生态变化的可视化 |
| [OneZoom](https://www.onezoom.org/life/) | 可缩放的生命树和分支导航，使用现实物种资料 |

### 补充视频

- [粒子模拟中文演示](https://www.bilibili.com/video/BV1v2AAzbEJ1/) · [生命引擎中文介绍](https://www.bilibili.com/video/BV11m421M7Wp/)
- [单细胞到多细胞的早期演示](https://www.bilibili.com/video/BV1LN411D77v/) · [五个模型编写进化模拟器的对比](https://www.youtube.com/watch?v=JgSct5QfYvA)

## 下一步分工

**dot 继续搜集、核实和整理。** 优先寻找从随机、无生命初态出发，能区分聚集、分裂、复制和跨代遗传的项目。其次关注个体级后代追踪、历史压缩和长期运行成本。每条新资料附原始链接，说明开局提供了什么、实际观察到了什么、有哪些限制。区分视频演示、作者报告、源码核对和独立复现。涉及代码复用时补充版本和许可证。

**Codex 负责技术选型、实验设计、实现与测试。** 参考以上资料评估最小可行范围，优先验证微观世界与追踪能力。若某项能力只能靠预设机制实现，请明确写出假设和代价，保留无生命开局的独立研究目标。
