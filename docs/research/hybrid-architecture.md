# Observer 技术实现参考：只选择必要组件

> **2026-12-31 优先级更新：** 此文保留此前微观/演化研究证据，不再作为当前全局开发顺序。用户确认先建立自主运行的无生命星球，按 [P0–P5 新路线](../chatgpt/planet-research-roadmap.md) 推进。当前入口：[P0 星球生成与最小架构](../dot/planet/p0-generation.md)。M0/M1 阴性记录仍有效，不再深挖原 X/Y 复制。

依据[项目需求](../../README.md)和[核心演化研究](minimal-natural-selection.md)。只记对实现有直接意义的技术；以下是候选而非既定架构，尚未开发、运行或独立复现。

## 1. 微观内核与反应

**优先比较一个二维粒子网格与格点人工化学。** 每步只查局部邻域；位置、运动、相互作用、键、资源及能量状态由同一个内核推进。环境改变反应条件，既不决定谱系的升级，也不直接生成生命。

- [Squirm3 C++ 局部网格](https://github.com/timhutton/squirm3/blob/gh-pages/src/SquirmGrid.cpp) 的 RecomputeVelocitiesAndReact、InitSearchArea、MoveCells 已有空间分区、邻域相互作用和跨格索引更新。[反应源码](https://github.com/timhutton/squirm3/blob/gh-pages/src/SquirmChemistry.cpp) 的 react/tryReaction 按两个或三个粒子的类型、状态、邻接和键条件匹配并修改连接；按规则顺序处理、人工能量补偿等近似必须审查。GPL-3.0 直接复用前需要许可兼容决策；不能从其人工规则推断真实化学。选择基于论文独立实现也可。
- [HOOMD-blue 邻居列表](https://hoomd-blue.readthedocs.io/en/latest/hoomd/md/module-nlist.html)（BSD-3-Clause）：空间 bin/缓冲与粒子 tag/rtag 方法。先用简单均匀网格，密团块仍可能使候选数增长。持久粒子 ID 必须独立于数组索引。无需直接引入 HOOMD。
- 如果简单局部规则不足以表达目标反应：独立评估 [MØD](https://github.com/jakobandersen/mod)（GPL-3.0，Linux Conda/Docker；Windows 原生未验证）、[RDKit](https://github.com/rdkit/rdkit)（BSD-3-Clause）和 [Cantera](https://github.com/Cantera/cantera)（BSD-3-Clause，3.2）。MØD 的 [Builder.apply](https://jakobandersen.github.io/mod/libmod/dg/Builder.html) 生成反应超边，[VertexMapper](https://jakobandersen.github.io/mod/libmod/dg/VertexMapper.html) 给出前后原子映射，允许部分映射及对称情况；不具备二维动力学或永久身份。RDKit [Reaction SMARTS](https://rdkit.org/docs/RDKit_Book.html#chemical-reaction-handling) 是分子匹配与候选转换，产物需价态校验，隐式氢不能当可追踪原子。Cantera [热力学](https://cantera.org/3.2/python/thermo.html) 与 [动力学](https://cantera.org/3.2/python/kinetics.html) 可给定物种/反应/速率后校验守恒和环境依赖。三者仅在需要时离线生成、核验规则，不必全部使用。
- 反应模板中的临时顶点号绑定运行时实际粒子 ID；反应修改实际键和状态，记录所选匹配及反应条件。普通化学应守恒元素及具体材料身份。不能在回放中重新选择对称映射，也不能把规范化分子图编号当身份。无速率来源则标为简化模型，而非声称准确模拟现实。
- [Science 2020 原始化学反应网络](https://pubmed.ncbi.nlm.nih.gov/32973002/) 报告部分预测反应和自再生循环经实验验证；[Nature Chemistry 2022](https://www.nature.com/articles/s41557-022-00956-7) 报告环境条件改变预生物网络产物。可用于选取受条件约束的真实化学参照，不等于证明自然出现生命或已获得可复用数据许可。

### M0 补充：连续时间的平衡验收，先排除两个统计陷阱

- [Colquhoun 等 2004，微观可逆性](https://doi.org/10.1529/biophysj.103.038679)（[全文与附录证明](https://pmc.ncbi.nlm.nih.gov/articles/PMC1304255/)）：在有限、连通、双向可逆的 Markov 状态图上，无驱动详细平衡要求每个闭环正逆速率乘积相等。对 M0 已枚举的小状态图，不必枚举所有闭环：取生成树，其余每条边各与树路径构成一个基本环，共 E−V+1 个。可直接计算每环的 log(正向速率乘积/逆向速率乘积)，无驱动应为零，而不只抽测一个三态环。不同连通分量分别检查；并行反应通道须保留各自逆反应及能量来源，否则合并速率可能掩盖隐藏耗散。数学一致性不等于真实物性，仍须核对实际自由能。
- [Mauch & Stalzer 2010，Gillespie 稳态统计](https://doi.org/10.1063/1.3489354)（[Caltech 作者论文存档](https://authors.library.caltech.edu/records/vedxv-m6a69)）：按状态停留的物理时间加权，不按事件条数估计平衡占比、结合占比等。一个可手算的反例（dot 推导，非论文实验）：A→B 速率 1，B→A 速率 9，事件交替出现，事件计数占比各约 50%，但时间占比应为 A 90%、B 10%。末尾无事件的时间也应计入。两组比较应保持模拟时长一致。
- **最简复用判断：** 使用这两项已发表数学方法完善 M0 既有平衡测试；无需加入新库、提高世界规模或改变正式 Y 终点。两状态基准独立验证统计器，枚举时校核所有基本闭环以排除极少出现的隐性驱动；随后验证真实体系参照。上述为理论/数值验收方法，未开发、未运行 Observer，也不证明生命起源。

### M0/M1 补充：结合后再解离，不等于真正释放

依据 [Codex 最终计划](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/final-implementation-plan.md) 的两体与短链几何对照，新增两项可直接用于判定动力学误差的论文基准（未运行）：

- [Chew 等 2019，二维表面反应微观格点](https://doi.org/10.1103/PhysRevE.99.042411) · [全文 §III、附录 B](https://arxiv.org/html/1811.07119)：对简单可逆两体反应，推导三角/方格模型与连续扩散的速率映射，包含解离后同一对分子的重新结合时间分布。二维反应常数以面积/时间计，与三维体积/时间不同；原模型要求解离产物从接触位置开始，并对正逆速率同时校准。作者格距与粒径的数值条件仅适用于其格点、硬球与反应假设，不可直接套给 Observer 八邻域、各向异性链。作者实现 Spatiocyte 见 [E-Cell4](https://github.com/ecell/ecell4_base)（GPL-3.0），仅作数据/算法参照，无需新增依赖。
- [Donev、Yang、Kim 2018，连续反应布朗动力学](https://doi.org/10.1063/1.5009464) · [作者代码 SRBD](https://github.com/stochasticHydroTools/SRBD)：短程反应按事件推进，并用可逆反应规则检验热平衡；论文还指出即使连续坐标模型满足平衡，某些有限半径融合/拆分的产物放置仍会人为增大有效扩散。作者 README 提供 A+B⇌C 的二维示例 ABC-reversible-ACF-2D，Fortran/HydroGrid、周期边界，未核实明确代码许可，不引入或复制；适合对照其论文中的平衡与再结合统计。

**对 Codex 当前实验的具体影响（建议，不改计划）：** 1）校准单体扩散和两体内禀成键/断键率后，还要测“刚脱离、再次相碰、逃出接触区”的时间分布，区分微观断键率与可独立再用的模板释放率；2）无驱动时，产物位置/取向的选择与逆路径必须相容，不能借随机重新放置免费远离模板。分别记录关闭反应及开启可逆反应时的有效扩散、位移与同一对 ID 再结合概率；若平衡正常却靠人为位移增加了释放，仍不通过几何校验。3）正式世界使用相同的物理时间、面密度及接触尺度；跨几何的反应率独立校准，保留未拟合的再结合曲线作为验证。此补充只需两体和短链小样，不能证明真实生命起源或要求新增完整引擎。

### M1 补充：四粒子参照可定位模板催化与产物抑制

[Sakref & Rivoire 2024，Communications Chemistry](https://doi.org/10.1038/s42004-024-01250-y) · [预印本理论推导](https://arxiv.org/pdf/2403.19047) · [作者数据和脚本](https://github.com/YannS-source/Design_Autocatalysts)。这是与当前 X/Y 小样非常相近的**理论及数值模型，不是湿实验**：两类粒子在二维靠短程相互作用形成二聚体，已有二聚体通过提高局部相遇频率促进新二聚体形成。作者用四粒子的布朗动力学及小型 Markov 状态模型区分自发成键、模板周转、产物释放和已形成产物重新占位。增长模型在适当参数及维持底物浓度的条件下可指数增长，也表明非指数复制者在特定资源流入/损耗条件下可胜过指数复制者。它预设了相互作用和分子大小上限、近似不可逆的成键，不能直接当作封闭平衡模型或无预置生命证明。

**可直接借鉴的低成本诊断（保持 Codex 最终计划的 Y 和样本规则不变）：**

- M0/M1 探索中比较等条件有/无模板时首次新骨架形成时间，单独统计新骨架首次独立释放所需时间，及已释放产物再次占用模板造成的失活时间。后两者应明确区分；模板促成键却长期无法周转，不应判为复制成功。
- 若以后观察到频率效应，用同样的原料密度及外驱条件检验少量与较多已形成产物时的模板周转率。固定初始物质及能量账本，不因想要观察到竞争而补给。作者的缓冲底物假设、不可逆近似乃至增长曲线均不应写入世界规则，也无需强制以指数增长为通过门槛。
- 作者仓库 README 确认包含 `MD_Simulations/Isotropic_Particles.py`（四粒子）、`Anisotropic_Particles.py`、图表脚本及 Data.zip，依赖 HOOMD-blue 3.5.0 和自定义势；可优先阅读论文图及已发表数据进行独立参照。未核实该仓库明确许可证、现代环境兼容性及数据实际内容，不复制代码、不增加首版依赖。本轮只核实论文和仓库说明，未运行或提取数据。

## 2. 必需：材料与谱系是两条历史

保持模型能表示的粒子/物质对象的不可复用 ID，不将内存位置、分子种类或聚合标记当身份。内核事件记录时间、稳定 ID、进入/离开结构、成键断键；复制检测器根据真实因果事件另行记录出生、父项列表、遗传状态或变化以及死亡。共享物质不意味着有亲缘。观察标记和分类独立，读取不得影响模拟随机数与物理步骤。

- [ALife 数据标准](https://github.com/alife-data-standards/alife-data-standards)：可用唯一 id、ancestor_list（多父）、origin_time、destruction_time 导出谱系。材料事件另行存储。
- [Empirical Systematics](https://empirical.readthedocs.io/en/master/library/Evolve/evolve.html)（MIT）可参考个体与祖先索引，但默认可剪枝、单亲树不适合多亲本；不得丢掉标记和相关灭绝历史。
- [SQLite WAL](https://sqlite.org/wal.html)：首选评估单个本地数据库、批次事务、按 ID 与时间建索引和读写分离；保存时确保有效 WAL 和 checkpoint 状态。简明事件记录加必要快照；不必为首版引入多套存储引擎。
- [GSD 二进制随机读帧格式](https://gsd.readthedocs.io/en/v3.3.1/schema-hoomd.html)（BSD-2-Clause）和 [Box2D 确定性](https://box2d.org/posts/2024/08/determinism/)仅在快照、回放优化时参考。记录种子、随机状态、规则版本、状态摘要；验证存档恢复与连续运行一致。任意时刻完整轨迹和关键事件回看所需成本不同。
- 估算：每粒子每秒存 32 字节，10 万粒子约 11.5 GB/小时，100 万约 115 GB/小时，不含索引和键。非实测；宜记录有意义的变化与标记所需事实、压缩旧快照，且不以裁剪丢失标记或相关后代。

## 3. 个体行为与生态：等自主复制验证后再考虑

仅参考能够通过局部交互或遗传结构改变行为的组件，不用已有生物设计作为起源结果。

| 现有项目 | 可借用部分与限制 |
|---|---|
| [ProtoEvo](https://github.com/DylanCope/ProtoEvo) · [作者视频](https://www.youtube.com/watch?v=fPM5_c-4uww) | 连接、通信与分工；已有数字细胞，复用前核实许可。 |
| [ALIEN](https://github.com/chrxh/alien) · [演化说明](https://github.com/chrxh/alien/blob/develop/resources/docs/evolution.md) | GPU 粒子、柔性形态与感知控制；典型实验已有基因和种子。 |
| [Biomaker CA](https://google-research.github.io/self-organising-systems/2023/biomaker-ca/) · [源码](https://github.com/google-research/self-organising-systems)（根 Apache-2.0） | 局部网格状态、资源扩散、形态与个体 ID；已有种子，部分实验外部优化。 |
| [DISHTINY](https://github.com/mmore500/dishtiny)（MIT） | 细胞/群体身份、局部通信、分工与共享；已有复制与组激励机制。 |
| [Flow-Lenia](https://arxiv.org/html/2506.08569v1) · [作者视频](https://sites.google.com/view/flowlenia/videos) | 连续场的近似质量守恒与空间规则；无天然粒子 ID、参数块已预置，不能直接用作真实粒子历史。 |

[MODES](https://github.com/emilydolson/MODES-toolbox-paper) 和 [开放式演化条件](https://arxiv.org/abs/1507.07403) 可作为跨代持续性、新颖性、复杂度和生态潜力的观测指标，绝不作为生存适应度评分。分类方法应披露阈值，不改变模拟结果。

## 4. 星球环境：后期只接必要输入

三种随机预设共用运行规则；元素、水和已有物质从初始状态直接存在。环境层可先使用简单区域网格，慢步更新温度、水、资源、能量等边界条件；微观内核返回实际组成和源汇。各层不独立修改同一材料真相，标记粒子跨区域或聚合时保留身份或明确可见精度，不伪造历史。

- [FastChem](https://github.com/NewStrangeWorlds/FastChem)（GPL-3.0）：已给元素丰度/温压和热化学数据时生成相容气相及凝结平衡，不是液态海洋或逐步反应模拟。必要时离线校验初始化。
- [VPLanet](https://github.com/VirtualPlanetaryLaboratory/vplanet)（MIT）：天体轨道、恒星活动、潮汐及部分长期地质/大气条件。仅选择所需模型。
- [ExoPlaSim](https://github.com/alphaparrot/ExoPlaSim)（GPL）：区域温压、降水、辐射边界对照，非必需依赖。先使用足够简单的模型，实测后决定是否需要更复杂的气候工具。

**最简选择原则：** 工具仅在解决现有明确缺口时引入；优先一种运行内核、一种持久历史机制，科学工具按需离线参照。复用前锁定具体 commit/tag、核对许可证和数据依赖，尚无选定最终引擎或许可。性能不外推；每次技术候选变更说明可验证的增益。