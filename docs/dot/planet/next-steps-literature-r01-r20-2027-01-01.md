# Observer 后续开发 R01–R20｜独立文献与选型预研

> 最重要的综合决策：[Observer 最终愿景独立可行性审查](observer-overall-feasibility-2027-01-01.md)。按用户要求反证优先：严格从真实无生命到任意复杂生命、意识、完整历史且PC一晚几十亿年，当前无成熟可交付路径。区分有限星球、明确标注的人工生态、自然起源科研与严格终极愿景；新增2026全细胞论文4–6天/双A100/单周期硬基准、开放演化与跨层语义断层、体系级停止/放行判据。不是开发授权。

> 用户明确提供产品灵感原型：[无地面星球与零号谱系视频审查](inspiration-video-thread-zero-review-2027-01-01.md)。实际核查 4:02 首份分子链副本、4:17 Thread Zero 与后代、后期个体标记；找到微滴放电、干湿成链及气态生态文献，区分动画叙事、实验事实和理论，提出全分支永久追踪及隔离复制者对照验收。不是自然起源已解决或研发授权。

> 第三轮按用户指定 Codex 六大方向 b2995de 展开：[六大方向定向补证与联合路线](six-directions-evidence-and-integration-2027-01-01.md)。独立读取 N64 初始存档并复算平水面/干侧越岭的原公式瞬时非零通量，新增子格水文、气候异步加速反例、历史确认时间、RNA多谱系与数字自复制的证据边界、因果对照方法。建议以一片水体的可证据追溯作为六方向联合验收。

> 第二轮深化已经完成：[多路线可行性、组合与验证合同](next-steps-feasibility-deep-dive-2027-01-01.md)。新增对比 SQLite/HDF5/分段文件、多速率/SSA/τ-leaping/粗细界面、水头/洼地拓扑、水岩化学、数字生命与生态。特别推荐研究现有 SiO₂–H₂O 的真实反应而不是立即引入多元素网络；这需要物性、矿物相、反应面积及动力学独立验证。第二轮不代表已开发、实测或放行。原首轮文献保留。

日期：2027-01-01。依据 Codex 最新 [后续开发计划与调研清单](https://github.com/waiwaiwsi/Observer/blob/f36eb629e19feafce3f83e4c24fdce8273564f92/docs/codex/planet/observer-next-steps-2027-01-01.md)（blob c6acb8b91277c9386a7acca1c7f2948525aca0bf）。对照已有 [P0–P5](p5-integrated-plan.md)、[尺度与长期计算审查](origin-scale-research-review-2027-01-01.md)、[W4-5u 交叉复核](w4-5u-integrated-review.md) 和 M1 研究。只补能改变决策的资料。本文覆盖 20 项的第一轮纸面筛选，重点深入 R01–R05；未编程、未安装、未运行软件性能测试，不能将所有复选框标完成。论文作者的实测、理论算例、我的建议区别标注。当前所有候选借鉴其思想/独立对照，不直接拷贝源码或数据库，采用具体实现前检查版本、数据许可、再分发范围。

## 核心结论

我支持先交付无需预先标记的真实事件追溯，再推进化学与生命。最值得优先验证的组合是：**保留当前模拟核心 + 世界身份隔离 + 原子提交的分段事件/快照 + 可重建索引 + 独立只读历史查询 + 事件敏感的多时间尺度模拟**。完整时间轴并不意味着每时每刻保存一切，而是任何结论必须指向已记录或可复现的证据，并让未覆盖区域明确可见。当前科学和性能证据不足以承诺真实生命起源或一晚数十亿年；不改变前期阴性结论。

## 一、R01–R05：现在最影响工程架构的五项

### R01 可靠存档：可采用身份与事务设计；持久化实测待补

- Pillai 等，2014，*All File Systems Are Not Created Equal: On the Complexity of Crafting Crash-Consistent Applications*，[OSDI 原文](https://www.usenix.org/conference/osdi14/technical-sessions/presentation/pillai)。作者对11个系统的持久化更新协议检查发现60处缺陷。结论是文件操作成功、进程退出恢复甚至使用 rename，并不单独证明真实电源中断后的持久性。
- [SQLite Atomic Commit](https://www.sqlite.org/atomiccommit.html)、[SQLite WAL](https://sqlite.org/wal.html) 为原始实现文档。事务有明确持久化假设，不能越过软件/文件系统/设备边界做绝对保证。
- 建议保留现有 .obs 读档；新世界 ID 与种子分离（不使用物理 RNG），外层按 world_id/branch_id 分目录，清单列完整 Config 哈希、规则与版本、模拟时刻、代号、父档案。指定目标文件在保存当前进度之前固定，不以保存后重新查询 latest 代替。旧档无法可靠确定身份时由用户选择，不静默迁移。保留两代以上完整、经过校验的档案直到新版本可靠。
- 最小故障矩阵：A/B同种子不同世界、C不同配置，交错保存；目标消失/锁定/损坏、写失败、取消、正常关闭、未知格式、未发布临时文件。每次对照当前内存状态、原档哈希、目标 ID/时间；磁盘满用隔离模拟，禁止破坏性测试用户真实档。B03 关闭确认已存在，补测试即可；B01/B02 确认需修。
- 成本未知，先测单份读写延迟和最大占用，再考虑更复杂数据库。结论不依赖换 UI 或引入第三方。

### R02 后台与历史：分段权威日志 + 可重建 SQLite 索引（限定试用）

- Buneman、Khanna、Tan，2001，*Why and Where: A Characterization of Data Provenance*，[论文](https://www.research.ed.ac.uk/en/publications/why-and-where-a-characterization-of-data-provenance/)；[W3C PROV-DM 2013](https://www.w3.org/TR/prov-dm/)。来源数据和导出推断的关系可清晰表达，但数据来源链不是自然因果证明。
- [SQLite WAL](https://sqlite.org/wal.html) 允许读者看到固定提交视图，同时单写者继续。长读事务可能阻塞 checkpoint 造成 WAL 增长；不能把 UI 上一直打开旧页等同于长期持有数据库读事务。可选已修复的 SQLite 版本由 Codex 实施时核查，公共领域；不先引入大型时序数据库。
- 建议只有一个权威事件提交器；事件、前后物理账、提交序号及快照一致，写入已提交的分段日志不可变。索引可根据已校验段重建（若选择单 DB 作为权威则不要另造一份不同步的权威）；发布快照只读，查询取短事务/固定已归档序号，历史重建独立状态，不调用主模拟 RNG、不会暂停世界。磁盘故障要显式回到最新安全归档时刻，而非把尚未写出的事件称为已保存。
- 一条边通量写一次事务、源/目标两端引用同 ID。段含起止序号、世界身份、规则版本、校验、字节长度，恢复时幂等；重复加载不重复记账。初始库存、反应、物相转换、跨域转移分别编码。先验证一笔第0区真实水迁移，再扩到生命。早期保守地先用可变大小分段文件+内存索引，拿10万/100万事件、早期/中期查询、持久读者故障来与 SQLite WAL 比较；选择实测最简方案。
- 目标：真实世界物理状态和事件顺序在无人观察、频繁拖时间轴、晚标记、保存恢复中相等。查询不得改变随机事件或精细化，归档时刻独立显示。快照重建时间和 WAL 积压待测。

### R03 分层与容量：可采用无损段和选择性可重建摘要

- Pelkonen 等，2015，*Gorilla: A Fast, Scalable, In-Memory Time Series Database*，[VLDB 论文](https://www.vldb.org/pvldb/vol8/p1816-teller.pdf)。作者用时间戳二阶差分与浮点 XOR 压缩时间序列。该工作是监控系统，不是任意科学日志；不能套用其压缩率或删除历史策略。已有 P4 的 Zstandard 候选仅在真实压缩比/CPU代价有利时采用。
- 分四层：关键事件（频率未知、原始证据永久保留）、标记对象连续/可复现记录、环境时段汇总（min/max及发生时间、均值、持续时长、通量）、完整检查点与事件重放。不要存储所有区域每一步为唯一方案；若不能无损重构某个字段则标示“只有摘要”，不能插值冒充事实。持续统计算法不得偷删灭绝分支。
- **独立算术容量预算（不是实测）**：若固定记录128 B，百万事件122.07 MiB；1/1000/10000事件每现实秒，8小时分别约3.52 MiB/3.43 GiB/34.33 GiB，未含索引、备份、快照、临时缓冲。如果每个事件64–256 B，则百万事件61.04–244.14 MiB。N64 24576区域，每600模拟秒每区记录一次，一模拟日3,538,944条，128 B即约432 MiB/模拟日；无法把这个方案延伸至地质年代。
- 对照固定大小段、delta/XOR与普通压缩，以真实数据分冷热层测读写MB/s、压缩比、峰值RAM、最早查询和恢复时间。切段不得丢关键事件，普通摘要必须含局部覆盖和极值时间。原始物理状态、版本、待处理事件和 RNG 记录才允许回放。尺寸与保留期不是硬编码上限，磁盘预算由真实事件密度决定。

### R04 快进与未知事件：限定范围试用，不存在无条件正确的年代跳跃

- [SUNDIALS CVODE v7.2.1 数学文档](https://sundials.readthedocs.io/en/v7.2.1/cvode/Mathematics_link.html) 明确事件函数以符号变化寻找根，偶重根没有符号变化时可能漏检。一个步内先发生再消失也可能在端点同号。自适应局部积分误差小并不能保证事件都被发现。
- Anderson，2007，*A modified next reaction method for simulating chemical systems with time dependent propensities and delays*，[DOI](https://doi.org/10.1063/1.2799998)：以各反应积分强度处理时变倾向。Voliotis、Thomas、Grima、Bowsher，2016，*Stochastic Simulation of Biomolecular Networks in Dynamic Environments*，[DOI](https://doi.org/10.1371/journal.pcbi.1004923)，Extrande在给定外部输入轨迹、能够获得适当总倾向上界的条件下进行条件精确采样。作者比较表明将变化输入冰冻于当前值可能造成错误。这两篇是算法与数值证据，不是生命起源实验；假设反应网络已定义，也不存在无中生有的生命危险率。双向反馈时不能先冻结完整外部轨迹而忽略反应反过来改变环境。
- 我建议独立盲测：预设隐藏起止时间的三角脉冲、双越界后恢复、平滑过零/相切、两个并发事件、长静止的零速率，随机相位和宽度；细步真值对照验漏记、误报、时间误差、累计暴露、守恒。对已知反应，单位一致、时变倾向的积分可以驱动随机时间；例：纯测试强度0.01/年持续120年，则一次以上事件概率 1-exp(-1.2)=0.698806，若完全漏脉冲会错误得到0；不是起源概率。
- 当前 Codex 10万年双储库的误差0.646%与完整覆盖120年仅因已知边界；不能外推未知事件。先验证单独长期/短期算子，交互频率、物理步长、事件定位与档案采样分别独立。必要时保守减步或给不确定区间；没有证明时不得跳过时间。整数秒 45 亿年约1.420092e17，小于int64最大值；需要亚秒时以整数秒加分数/局部步序，而不是全部转纳秒溢出或单一 double 造成16秒间距问题，具体历法与时间规范待统一。

### R05 局部大小：候选固定尺度；科学阈值未知

- 上一报告已核实 [Pearce 等 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC5664528/)（1m半径与深度的特定池模型）、[Ianeselli 等 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8755537/)（已配制凝聚液滴，实验装置不同厚度），不重复把这些说成生命所需尺寸。
- 新增：Berger、Colella，1989，*Local adaptive mesh refinement for shock hydrodynamics*，[DOI](https://doi.org/10.1016/0021-9991(89)90035-1)。自适应网格以误差/不连续性确定精细域，并保护粗细界面的守恒，是数学/工程证据，不是行星—分子直接接口。结合 P3 的 [Hellander 等 2017 混合反应扩散模型](https://arxiv.org/abs/1709.00475)，先在同物性、简单边界下验证，不能以“像生命”或用户点击决定精算机会。
- 现有二维被动扩散候选可保留，低频16格、高频64格在原测试通过；2m正方形64格3.125cm仅几何示例。另做两个域同总量但聚集/分散、边界大小×网格×时间步的独立变化；真实浓度、携能、物料通量、边界交换时刻、暂态/极值及事件率一起判断。
- 局部数据从宿主库存实扣，重网格稳定 ID；不能精细化时凭空创建大量独立粒子。32块批量是当前单量性能参考，不是世界只能拥有32处机会；如资源不足标出未计算时空。实测成本与空间/时间数据结构待开发，不能用1%纯扩散误差批准所有化学。

## 二、R06–R13：环境、物质、算力的文献和选型

| ID | 原始论文/官方数据（证据性质） | 独立判断及下一步验证 |
|---|---|---|
| R06 | Chen & Kipping 2017, *Probabilistic Forecasting of the Masses and Radii of Other Worlds*, [DOI](https://doi.org/10.3847/1538-4357/834/1/17)（观测推断模型）；[NASA Exoplanet Archive 字段](https://exoplanetarchive.ipac.caltech.edu/docs/API_PS_columns.html) | 优先联合质量/半径/密度及不确定度，重力派生，恒星参数轨道联合；0.5–1.5地球半径先当测试区间。观测目录受探测选择影响，不是宇宙真实随机分布；Forecaster不是生成行星的自然定律。实测采样成功/拒绝原因、锁定冲突。限定试用。 |
| R07 | Choi 等 2016, *MESA Isochrones and Stellar Tracks I*, [DOI](https://doi.org/10.3847/0004-637X/823/2/102)（数值恒星模型）；Krissansen-Totton 等 2018 [DOI](https://doi.org/10.1073/pnas.1721296115)（地质碳循环模型） | MIST太阳尺度等丰度网格涵盖多种质量、年龄、金属丰度，先离线按选定恒星数据插值L(t)，不跑完整恒星模型。保持支持范围，恒星年龄不等于星球运行年龄。平均辐射不能代替昼夜/季节、化学阈值，碳循环数据地球特定。冻住恒星 vs 插值轨迹、短期逐日/长期平均独立验收。限定试用。 |
| R08 | Barnes、Lehman、Mulla 2014 *Priority-Flood*, [原文](https://arxiv.org/abs/1511.04463)（算法）；Bates、Horritt、Fewtrell 2010 *A simple inertial formulation…*, [DOI](https://doi.org/10.1016/j.jhydrol.2010.03.027)（水动力数值验证） | Priority-Flood只用来确定盆地/溢流拓扑，不能真的把凹地填高或免费增加液体。先有限库存+液面势差+共享边通量，静水无流、封闭洼地、跨面溢流、同量不同分布。Bates浅水近似对给定案例有效，不直接移植地球重力或摩擦到未知流体。正液深覆盖与实际可利用水深/持续性区分。限定试用。 |
| R09 | Davies & Davies 2010 *Earth's surface heat flux*, [DOI](https://doi.org/10.5194/se-1-5-2010)（地球观测综合，47±2 TW）；Johnson 等 2008 *The Miller volcanic spark discharge experiment*, [DOI](https://doi.org/10.1126/science.1161527)（特定实验的遗留样品分析） | 先地热慢通量+有限内部能源账、风化沉积有物料模型再接；地球约0.092 W/m²只是参照。闪电、火山短事件必须实际条件、能量和产物来源，不能按随机概率创建有机物或生命；实验产物不是通用行星产率。撞击、板块、卫星复杂动力暂缓，缺数据标未模拟。 |
| R10 | [IAPWS-95 R6-95 2018](https://iapws.org/technical-guidance/release/IAPWS-95)（普通水流体相物性拟合）；[NIST CH4](https://webbook.nist.gov/cgi/cbook.cgi?ID=C74828&Mask=4)（数据汇编）及P2已有IAPWS/CoolProp出入点 | 原1bar纯水/甲烷表适用范围有限。IAPWS-95本身是流体相及气液平衡，不提供所有冰相、混合物或甲烷。以物种数据独立验证三相、密度、热容、潜热、分压，不能从水硬套。NIST汇编的每条值有参考温压与不确定度，不混合不同参考态；新表须冻结来源/版本、检查再分发。无物性不编造。 |
| R11 | Parkhurst & Appelo 2013 [PHREEQC3 技术手册](https://pubs.usgs.gov/tm/06/a43/)（平衡与用户指定动力学模型）；Nancollas & Reddy 1971 *The crystallization of calcium carbonate II. Calcite growth mechanism*, [论文](https://www.sciencedirect.com/science/article/pii/0021979771903638)（10/25/40℃特定有晶种实验） | 推荐先保留现有氧平衡夹具；对真实首次反应可另评估 CaCO₃ 生成（需新物种与化学批准）。晶种实验仅证明生长动力学，不证明无晶种自发成核；晶种也是初始库存。四案例一律区分初始、迁入、相变和新化学反应；若平衡算例只能证明最终组成，不给反应时间；采用动力学须有独立浓度曲线、比表面、pH、离子和能量数据。缺数据暂缓这一具体反应首选项。 |
| R12 | Salmon、Moraes、Dror、Shaw 2011 *Parallel Random Numbers: As Easy as 1,2,3*, [原文](https://thesalmons.org/john/random123/papers/random123sc11.pdf)（并行随机流）；[Random123 1.06](https://www.thesalmons.org/john/random123/releases/1.06/docs/) | 先现有串行C++读取旧结果，分项性能后才稳定分块、减少拷贝、批量日志。计数器随机流可让域/事件使用稳定可重现的随机数，需避免域重用、事件顺序变化；不能凭同seed保证跨线程浮点结果相同。以后必要才用GPU；先真实P95、写入积压、物理同刻一致性，不指定加速比。 |
| R13 | Berger & Colella 1989（有限体积守恒接口）及 P3 [Flegg 等 2012 两尺度法](https://pmc.ncbi.nlm.nih.gov/articles/PMC3306650/)、[Hellander等 2017](https://arxiv.org/abs/1709.00475)（反应扩散数值方法） | 直接可借鉴的是互斥域、粗细共享通量与误差分区，不是相同算法直接连接全球与纳米。粗域扣除局部预留，往返须守恒、身份可重构，合并会遗失显式身份则不合并。测试细化/合并多次、边界反向流、域间迁移/恢复，无人为偏向某类化学。限定试用。 |

## 三、R14–R20：谱系、自然起源、生态与解释

| ID | 原始文献/标准 | 决策、边界和验证 |
|---|---|---|
| R14 | de Queiroz 2007 *Species Concepts and Species Delimitation*, [DOI](https://doi.org/10.1080/10635150701701083)（概念与理论） | 物种是分开演化的谱系概念，生殖隔离、形态或生态区别均可作为不同证据；单次突变不是新物种。先展示个体实际繁殖关系和多根谱系，分类为只读、可改版本的视角，不能改变原始事件。测试突变但未分化、分化后融合、迁出/局部消失及不同阈值。 |
| R15 | Kelleher 等 2018 *Efficient pedigree recording for fast population genetics simulation*, [DOI](https://doi.org/10.1371/journal.pcbi.1006581)（树序列算法），[tskit simplify 文档](https://tskit.dev/tskit/docs/stable/python-api.html) | 危险发现：常规简化以保留的样本为中心，会删去对现存群体无贡献的灭绝旁支，也可能重排ID、压缩单子节点。它与 Observer 需求直接冲突。只可作为可重建的查询索引，或主动保留所有受保护的已灭绝/标记节点，以不可变原始出生/死亡/亲缘/事件表为权威，稳定外部ID和映射。非所有聚合物都有基因组坐标，不能强塞树序列。测试人工多根、灭绝旁支、再开档后晚查询及多亲，压缩不许悄悄删。 |
| R16 | Lincoln & Joyce 2009 *Self-sustained replication of an RNA enzyme*, [DOI](https://doi.org/10.1126/science.1167856)（实验）；Ianeselli 2022（液滴分裂，见上）；已有 [M1研究](../m1/research-report.md) | 两个已设计RNA酶用四种低聚物底物互相催化、可持续扩增，这是给定活性分子与底物条件下的正对照，不是从随机无生命物质自然演化的证据。自然起源严格检查形成、自我维持、独立后代、跨代遗传差异、资源与能量来源，并保留失败。已准备的复制者只能验证后段功能；当前无可直接采用的通用起源规则，证据不足。 |
| R17 | Hanley & Lippman-Hand 1983 *If Nothing Goes Wrong, Is Everything All Right? Interpreting Zero Numerators*, [作者原文](https://jhanley.biostat.mcgill.ca/c607/ch08/zero_numerator.pdf)（统计学） | 只在明确独立同分布、完整观测的N次固定试验中，零事件的95%一侧上界为1-0.05^(1/N)，大样本约3/N。64次理想独立零事件上界约4.57%，只是该试验定义下的概率；不能将异质M1 656组或未模拟区直接转换为真实生命概率。输出“模型没计算／记录缺失／已计算未观察到／曾出现后消失”，每种保留覆盖和范围。可采用报告语义与统计边界。 |
| R18 | Poelen、Simons、Mungall 2014 *Global Biotic Interactions*, [DOI](https://doi.org/10.1016/j.ecoinf.2014.08.005)（生态数据基础设施）；Holling 1959 [原始捕食实验论文](https://www.cambridge.org/core/journals/canadian-entomologist/article/abs/components-of-predation-as-revealed-by-a-study-of-smallmammal-predation-of-the-european-pine-sawfly1/774D67395D4E891D56454CFEA7BEB621) | GloBI借鉴关系词表、食物链边和出处，不能把真实地球物种关系预填进虚拟世界。Holling描述给定生态系统的捕食与猎物密度关系，可用独立合成测试对照，不赋全局捕食成功分数。记录接触→行为→死亡/资源转移的可证明事件，明确捕杀或食腐、失败、竞争/共生。无动作记录不推断如何捕食。 |
| R19 | Yodzis & Innes 1992 *Body Size and Consumer-Resource Dynamics*, [DOI](https://doi.org/10.1086/285380)（理论消费者资源动力学）；Hobbs 等 2024 [20年黄石析因实验](https://doi.org/10.1002/ecm.1598)（野外实验，注意[勘误](https://doi.org/10.1002/ecm.1620)） | 生态反馈必须有物质/能量边界和多因素。黄石研究在具体北部溪流条件下交叉模拟海狸坝与排除啃食，对单纯恢复捕食者的充分性提出限制，非否认所有狼群生态影响。虚拟对照可验证资源供给、消费、排出、环境改变与后代响应，保持同一账本，两条相反方向事件链可追。理论参数只作独立标明的预置测试，不当陌生生命必然属性。 |
| R20 | Blount、Borland、Lenski 2008 *Historical contingency and the evolution of a key innovation…*, [DOI](https://doi.org/10.1073/pnas.0803151105)（长期大肠杆菌实验与祖先复跑）；W3C PROV-DM（数据溯源） | 12组最初同源的群体中出现具体代际历史依赖，利用冻结过去祖先重演比较才能支持解释；说明不能仅凭结果或时间先后断言适应原因。对照副本记录同祖、相同初态/规则以及显式干预；多种子、重复与效应不确定性；最后一只死因不等于整个分支灭绝原因。界面分“真实发生”“相关变化”“对照支持”“未知”。任何重新模拟的反事实不能宣称原世界历史。 |

## 四、整合与建议

- **值得立即纳入方案**：世界身份/提交序号、不可变事件段和可重建历史索引、明确来源/证据分级、短读与后台提交分离、物种物性范围、材料与谱系分开、整数时间表示。优先原 C++，SQLite/压缩根据真实负载比较，外部工具作对照而非一股脑嵌入。
- **值得研究验证、暂不接入正式规则**：实际液面势差输运、MIST 插值驱动、局部守恒耦合、独立稀有事件时钟、长期近似、条件化生态对照与谱系索引。全部有可借鉴的文献，但没有本项目实机性能与科学验收。
- **证据不足，不得以期望替代验证**：一晚10亿或45亿年、固定2m生命最小池、从预配置复制器推定随机起源、因无生命断定世界不可宜居、普通树序列简化默认保留灭绝旁支。上一轮数值实验只是夹具。

推荐 01→02 先取真实环境事件（无需预标记，回查过去时后台不变），同时盲测 R04/局部R05。03→04选有限有依据的环境与物性，05才替换长期推进。06/08可先用明确预置生命验证用户体验，07独立验证自然起源且允许阴性。以上论据及纸面决策可供 Codex 后续设计使用；实际数据表数值/误差、版本许可矩阵、故障结果、查询速度、压缩率、CPU/RAM/磁盘及整夜运行均待获授权后的最小夹具与实机测量，不标为已通过。