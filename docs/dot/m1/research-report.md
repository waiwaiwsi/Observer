# Observer M1 · 独立科研报告：模板辅助组装距离持续遗传复制还有多远？

2026-12-31 · dot（M1 科研负责人） · 当前状态：M0 已由用户本机复验通过，并经 dot 独立复验，[M0 验收报告](../m0-acceptance-report.md)。M1 尚在准备阶段。本报告依据[核心需求](../../../README.md)、[最终实施计划](https://github.com/waiwaiwsi/Observer/blob/9cdfe253b504cabe3cd61081f58bfb3bab92b26d/docs/codex/final-implementation-plan.md)的研究假说及独立检索的原始实验、理论论文和开源文档，不依赖其他助手的判断；尚未运行任何 M1 模型、做湿实验或修改他方文件。与既有[工程参考](../../research/hybrid-architecture.md)和核心演化研究互补，以 M1 的可证伪问题为主，不复制旧资料。

## 一、结论先行

**支持 M1 的科学问题，不预先支持其答案。** 确有非酶促模板成键、局部化学识别、产物释放、原模板周转及跨两代信息传递的实验；也有特定人工 DNA、核酶和纳米材料在外界供料/驱动下反复复制的实例。但没有发现一项实验证明 Observer 当前 X/Y 的简化局部规则可从散粒连续产生可遗传复制，更没有证明从真实无生命星球必然产生生命。M1 应被视为研究一个可能失败的物性假说，而非复刻已验证的生命起源机制。

最有决定意义的三条独立证据：

- **2025 年的直接定量反例：** Burger 等研究 C/G 二聚体，发现模板几乎被底物占满时，真正慢的仍是化学成键。仅提高吸附强度不一定提高复制。这是应该放在首轮的阴性可能性。
- **2018 年二字母/四字母对照：** Hänle 与 Richert 在人工酶自由两轮 DNA 化学复制中观察到四字母的错误灾难；二字母体系较好，但依赖外部操作，且约一半产物才具有正确分子质量。X/Y 值得作为最小探针，不是自然核酸的充分模型。
- **2017 年撤稿的警示：** Jia 等曾报告短肽阻止 RNA 快速重新退火，后因重复失败及实验伪影正式撤稿。我们必须验证物理状态和实际材料事件，而不是从漂亮图形、聚团数量或关联信号推断复制。

以下分级：**[实验]** 已发表真实材料实验（作者报告，未独立复现）；**[理论]** 数学/计算模型；**[假设]** 现有证据尚不能支持的 Observer 物性；**[建议]** dot 的分析和设计建议。论文中的作者推断另行标记。以出版 DOI、原文、作者公开资料为证；部分出版页面全文访问受限，引用其可核实的摘要、图注或公开原稿，不声称审阅了不可访问的全部数据。

## 二、真实化学是否存在局部吸附、排列和成键？

### 2.1 矿物表面：有实验证据，但表面不是信息模板

| 原始论文 | 实验结论及边界 |
|---|---|
| J. P. Ferris、A. R. Hill Jr、R. Liu、L. E. Orgel (1996). *Synthesis of long prebiotic oligomers on mineral surfaces*. Nature. [10.1038/381059a0](https://doi.org/10.1038/381059a0) | [实验] 活化核苷酸/氨基酸在矿物表面经过多次投料能长到最多约 55 个单元，而对应溶液反应通常最长约 10。数据支持表面吸附和有限空间提高有效聚合；并非未活化单体自行聚合，也非所有体系均达 55，更非遗传复制。 |
| G. Ertem、J. P. Ferris (1996). *Synthesis of RNA oligomers on heterogeneous templates*. Nature. [10.1038/379238a0](https://doi.org/10.1038/379238a0)；后续 (1997) *Template-directed synthesis using the heterogeneous templates produced by montmorillonite catalysis. A possible bridge between the prebiotic and RNA worlds*. JACS. [10.1021/ja970422h](https://doi.org/10.1021/ja970422h) | [实验] 蒙脱石催化生成的异质连接 oligo(C)，甚至全部 2′–5′ 键的 oligo(C)，能指导互补 oligo(G) 形成。这把表面聚合与下一步模板作用连接起来；只验证特定同聚序列和已准备好的活化物，不验证反向 G→C、释放及持续复制。 |

**对 M1 的启示：** [建议] 不要把吸附简单理解为“模板令正确物质自动黏上”。表面可能增加局部浓度、定向、降低扩散逃逸，也可能捕获长链使它无法再用。只需先引入局部排斥、有限接触半径、可逆选择性结合、方向性和位置相容的成键，不必现在加入矿物种类、地质或表面催化专用开关。若原料在任何固定凸起附近都会更容易成键，即是浓度/几何富集，不是序列遗传。矿物自身并不因产物形成而被复制。

### 2.2 核酸模板的化学机制：排列不是充分条件

1. **Walton & Szostak (2016).** *A Highly Reactive Imidazolium-Bridged Dinucleotide Intermediate in Nonenzymatic RNA Primer Extension*. JACS. [10.1021/jacs.6b07977](https://doi.org/10.1021/jacs.6b07977)。[实验+机理] NMR、制备中间体及动力学实验支持活化核苷酸先形成桥联二核苷酸，再结合于模板，发生引物延伸。这否定了“两个互补粒子相邻就自动成键”的充分性。结合的空间位置、活化离去基团及适当的反应几何都重要。
2. **Giurgiu、Li、O’Flaherty、Tam & Szostak (2017).** *A Mechanistic Explanation for the Regioselectivity of Nonenzymatic RNA Primer Extension*. JACS. [10.1021/jacs.7b08784](https://doi.org/10.1021/jacs.7b08784)。[实验] 相邻两个正确配对有利于中间体取向、连接速率及典型 3′–5′ 键形成；错配和不合适几何同时降低速率与键型选择性。非典型 2′–5′ 键并非一律致命，有些仍能充当模板。结论只适用于相关 RNA 化学；X/Y 无需预置一套复杂核苷酸规则。
3. **Prywes、Blain、Del Frate & Szostak (2016).** *Nonenzymatic copying of RNA templates containing all four letters is catalyzed by activated oligonucleotides*. eLife. [10.7554/eLife.17756](https://doi.org/10.7554/eLife.17756)。[实验] 活化短寡聚体辅助复制混合序列；但一次反应超过 7 个新增核苷酸时产率低，辅助三聚体还会竞争重叠位点。较长功能段采用固定模板/引物、依次添加反应物，最后以竞争性核酸置换释放。展示化学剪接与拷贝的可行性，但不是在一锅无干预的连续自复制。
4. **Duzdevich、Carr、Colville、Aitken & Szostak (2024).** *Overcoming nucleotide bias in the nonenzymatic copying of RNA templates*. NAR. [10.1093/nar/gkae982](https://doi.org/10.1093/nar/gkae982)。[实验] 通过随机序列的短寡聚体与活化单体混合、测序评价随机模板，改善原本难复制的 A/U 序列并减少部分错配偏倚。仍使用预制自引发模板构建物、特定化学环境与底物。文章讨论长寡聚物过多也可能打乱序列信息；未完成从原料到多代自维持复制的闭环。

**最重要的反例（直接影响 M1）。** Ludwig Burger、Franziska Welsch、Eric Kervio、Marc Henker、Gabrielle Leveau、Ulrich Gerland、Clemens Richert (2025). *A quantitative model of enzyme-free copying of RNA with dimers*. NAR. [10.1093/nar/gkaf987](https://doi.org/10.1093/nar/gkaf987)，[论文数据/程序](https://doi.org/10.5281/zenodo.17079485)。

- [实验] 研究比较四种强配对 C/G 二聚体；通过 NMR 活化实验、抑制实验和延伸动力学估计不同参数。有效解离常数均在亚毫摩尔范围，实验二聚体各为 2 mM，因此作者认为模板几乎被占满。作者拟合的已结合活化二聚体磷酸二酯成键率仅约 0.0014–0.016 h⁻¹。
- [实验+理论] 环化等副反应消耗底物，动力学模型进一步指出完整连接的化学步骤而非底物结合是瓶颈，较大片段间先连接的替代路径可能绕过部分慢步骤。这里的成键速率取自拟合，并非独立直接测得的每个单分子速率；强配对和高浓度也不代表所有 RNA 原料。
- [建议] 对同一组合分别测 **接触率/停留时间、已正确取向且活化的结合态暴露时间、每单位暴露时间的成键率、成键后产物释放**；不要只测“多接触 → 多长链”。优先用文献补充表/程序离线对照，未核实数据代码许可与运行条件，本轮未复制、安装或运行。绝不将小时速率直接代入人工 X/Y 时间。

这直接检验 Codex 的初始 M1 假说：**保持 M0 的基础成键率，几何约束本身是否足以产生差异组装？** 若不足，首先允许这个简化假说失败，而不是因为模板存在就按整个正确序列加速。只有真实的局部取向/化学中间态可解释速率变化时，才提出普适的新反应规则，单独标注为模型版本变更。

## 三、独立产物、释放与产物抑制：艰难之处

### 3.1 模板和产物的双重作用

**Rosa-Gastaldo、Ara、Dalla Valle、Visentin、Gabrielli (2024).** *Recognition-Encoded Molecules: A Minimal Self-Replicator*. Chemistry – A European Journal. [10.1002/chem.202401667](https://doi.org/10.1002/chem.202401667)。

[实验] 特制氢键识别基团的合成二聚体能促进互补单体形成亚胺。阻断识别、加入竞争抑制物等对照支持模板途径；图 7 中模板类似物浓度的平方根与起始反应率近似线性，作者给出约 59 M⁻¹ᐟ² 的效率。产物与模板结合造成抑制；非模板背景反应始终存在。作者未观察到明显 S 型增长，并将其与抑制相容的抛物线增长联系起来。

[理论示意，dot 推导] 如果可用产物 P 形成失活双聚体 P₂，在快速结合平衡的简化下，总量近似 P_total=P+2K·P²，当双聚体占优时自由 P 约与 √P_total 成比例。即使已有的复制体越来越多，新的有效模板也未必按比例增长。此推导不是所有自催化的定律、不是把平方根写入 Observer 的全局规则；真实系统还受资源、位置、速率和损耗控制。

**Sakref & Rivoire (2024).** *Design principles, growth laws, and competition of minimal autocatalysts*. Commun. Chem. [10.1038/s42004-024-01250-y](https://doi.org/10.1038/s42004-024-01250-y)，[作者代码](https://github.com/YannS-source/Design_Autocatalysts)。

[理论/数值] 四粒子二维布朗动力学与 Markov 状态模型说明：太弱的模板无法富集，太强的模板/产物互补使周转慢，适宜的结合能中间区间才可能提高催化；在特定底物供给和损耗条件下，非指数增长者也可能竞争取胜。部分参数区间确能自主指数增长，但模型预设相互作用、二聚成键和底物条件，不是从真实分子发现普遍物性。参考其状态拆解与对照曲线，不直接合入 HOOMD/代码（许可待确认）。

[建议] 一次断键不能直接算独立产物。需同时记录多点全部脱离、脱离后逃出接触区域、有效独立持续时间、反复重结合、产物占据其他模板造成的失活。先在单模板小样区分“从没形成”“形成但粘死”“释放后迅速复合”“已释放但不能产生下一份”“可以重复周转”五种结果。弱、中、强需以对应的物理能量/速率比冻结，而不是按复制成功率倒推最漂亮参数。

### 3.2 环境能否释放产物？有实验，但须分别记账

| 原始论文 | 支持什么，不能推出什么 |
|---|---|
| A. Mariani、C. Bonfio、C. M. Johnson、J. D. Sutherland (2018). *pH-Driven RNA Strand Separation under Prebiotically Plausible Conditions*. Biochemistry. [10.1021/acs.biochem.8b01080](https://doi.org/10.1021/acs.biochem.8b01080) | [实验] UV/CD 热熔及凝胶证明 pH 可调双链稳定性，某些条件下不必用极高温度；不同 GC 比例、降解/水解和离子条件会影响效果。它证明了释放机制的一部分，未证明完整多代复制。 |
| Lijun Zhou 等 (2019). *Non-enzymatic primer extension with strand displacement*. eLife. [10.7554/eLife.51888](https://doi.org/10.7554/eLife.51888) | [实验] 短入侵链经局部突出端和分支迁移打开预先占用的 RNA 模板，允许非酶促引物延伸；简单单步测量的打开/关闭占比约 2:3。依赖已设计的短片段/突出端，不要求整个双链先脱离，但未实现长期复制循环。 |
| Christine He、Adriana Lozoya-Colinas、Isaac Gállego、Martha A. Grover、Nicholas V. Hud (2019). *Solvent viscosity facilitates replication and ribozyme catalysis from an RNA duplex in a model prebiotic process*. NAR. [10.1093/nar/gkz496](https://doi.org/10.1093/nar/gkz496) | [实验] 黏性溶剂与热循环帮助长 RNA 两条链进行信息传递，也能促进新核酶由双链变回功能折叠；没有黏性热循环的对照可不出现产物。关键限制：实际连接短片段用了 T4 RNA ligase 2 蛋白质连接酶。**只可作为分离/扩散对照，不能当作全程非酶复制。** |
| A. Calaça Serrão、S. Wunnava、A. V. Dass、L. Ufer、P. Schwintek、C. B. Mast、D. Braun (2024). *High-Fidelity RNA Copying via 2′,3′-Cyclic Phosphate Ligation*. JACS. [10.1021/jacs.3c10813](https://doi.org/10.1021/jacs.3c10813) | [实验] 特定已带环磷酸的片段在低盐碱性环境发生模板连接，研究报告连接位点两端保真度 82% 和 91%，借助短模板五次连接形成 96-mer。但温度取舍、片段长短与错配仍显著；短结合区在某条件七天仅约 3% 产率。低盐有利于设计后续分离，不代表连续反应已实现；两端位点保真度也不是整条序列全正确概率。 |

**反面证据：务必保留撤稿案例，不得用被撤文章宣传可行性。** T. Z. Jia、A. C. Fahrenbach、N. P. Kamat、K. P. Adamala、J. W. Szostak (2016). *Oligoarginine Peptides Slow Strand Annealing and Assist Nonenzymatic RNA Replication*. [原文 10.1038/nchem.2551](https://doi.org/10.1038/nchem.2551)，**已撤稿**；同作者 2017 年 [Retraction Note, 10.1038/nchem.2885](https://doi.org/10.1038/nchem.2885)。原本称短肽可让再退火变慢很多倍，但作者后来无法重复，发现溶液转移与浓度比误差可造成假阳性，液滴融合、沉降、交换和散射会扰动读数。不能把该“数千倍”作为参数或有效证据。对照到 Observer：聚团造成局部观测密度、同一材料重复计算、周期边界镜像、检测器把事后接触当模板先前因果，都可制造类似的漂亮假结果。需要真实独立 ID/带时间的接触与成键事件和阴性回放，不依赖仅从渲染识别的统计。

**[建议] M1 初始不应为了保证成功而引入温度/pH 循环。** 先检验固定环境的热可逆释放；若确实粘死，报告失败环节，再以预先定义、对所有分子一致的外部环境周期作为独立假说。其输入热、外功、浓度改变、扩散与损伤均单独核算。温度升高不能只破坏母子弱键、却免费保留所有强键和活化原料。绝不触发“复制完成才释放”，也不要求某个生命阶段才开启新的自然规律。

## 四、是否真有原模板持续作用、新产物继续模板？

### 4.1 真实跨代证据：强阳性与精确边界

| 论文（原始实验） | 达成的层级 | 必须保留的预设及限制 |
|---|---|---|
| **T. Wang 等 (2011).** *Self-replication of information-bearing nanoscale patterns*. Nature. [10.1038/nature10500](https://doi.org/10.1038/nature10500) | 人工设计 DNA 瓦片，七瓦片母代→互补女代→孙代；AFM 验证序列。孙代正确比例估计约 31%（仅 18 个样本）。[全文](https://pmc.ncbi.nlm.nih.gov/articles/PMC3192504/) | 外加预编程互补瓦片、实验步骤、竞争链及加热释放等，未证明从普通物质涌现；有代际错误，不能据少量正确图片声称稳定指数复制。是 M1 A→B→C 的非常贴切的物理结构阳性对照。 |
| **X. He、R. Sha、R. Zhuo、Y. Mi、P. M. Chaikin、N. C. Seeman (2017).** *Exponential growth and selection in self-replicating materials from DNA origami rafts*. Nat. Mater. [10.1038/nmat4986](https://doi.org/10.1038/nmat4986) | 预制 DNA origami 单元组成的人工结构，在温度/紫外周期报告 24 轮后逾 700 万份复制件，并通过不同 pH 发生差异复制。 | 预设 DNA 识别与横向光交联，外部能量及外界料件，已设计目的结构。不能将其预置复制规则或选择环境当成 X/Y 自然已有物性。 |
| **E. Hänle、C. Richert (2018).** *Enzyme-Free Replication with Two or Four Bases*. Angew. Chem. Int. Ed. [10.1002/anie.201803074](https://doi.org/10.1002/anie.201803074) | 酶自由 DNA 第一轮与第二轮拷贝；二字母 C/G 对照中，20 个拷贝步骤后约半数女代具有正确分子质量；四字母反而错误产物压倒正确产物。 | 需外部反应步骤，包括可逆终止、连接及捕获链。不是自然无干预自复制；分子质量正确也不能独立排除等组成错序。最贴合 X/Y 的二字母可行性与保真度瓶颈。 |
| **E. Edeleva、A. Salditt、J. Stamp、P. Schwintek、J. Boekhoven、D. Braun (2019).** *Continuous nonenzymatic cross-replication of DNA strands with in situ activated DNA oligonucleotides*. Chemical Science. [10.1039/c9sc00770a](https://doi.org/10.1039/c9sc00770a)，[补充材料](https://www.rsc.org/suppdata/c9/sc/c9sc00770a/c9sc00770a1.pdf) | 两条 24 nt DNA 各催化对方由四个 12 nt 片段组装；热循环熔解后可再作为模板；经历多次连接/熔解，能抵抗指数稀释。HPLC-MS 和副反应动力学模型给出支持。 | 需精心设计的长片段及预置模板、EDC 化学活化和周期环境；作者量化了活化副反应。这是很强的**非酶促**重复交叉复制证据，但短片段已经承载大部分信息，不是任意单体序列复制，也不是无供料封闭世界。 |
| **T. A. Lincoln、G. F. Joyce (2009).** *Self-sustained replication of an RNA enzyme*. Science. [10.1126/science.1167856](https://doi.org/10.1126/science.1167856) | 两种 RNA 酶互相催化连接四种底物，持续指数放大约每小时倍增；有串行补料转移以及竞争/重组。 | 已经具备经过实验室优化的 RNA 核酶催化能力，非蛋白酶不等于非酶促；底物为预制特异片段。此前构建曾因非生产性复合体而增长缓慢甚至失败。应作为多代正对照，不应移植其先验催化机制。 |
| **J. Attwater 等 (2025).** *Trinucleotide substrates under pH–freeze–thaw cycles enable open-ended exponential RNA replication by a polymerase ribozyme*. Nature Chemistry. [10.1038/s41557-025-01830-y](https://doi.org/10.1038/s41557-025-01830-y) | 核酸三聚体既能停留在分离的模板上抑制退火，又是给定聚合核酶的底物；pH/冻融和稀释补料条件下，双链两方向被反复复制，也探索随机/未播种模板库。 | 起点已存在聚合核酶，提供三核苷三磷酸及调配环境；“无额外模板种子”甚至达到 73 轮的实验仍有核酶和底物，不是无生命基本单元下自然出现复制。支持外部环境、动力学捕获与供料机制，不支持 X/Y 自发拥有核酶。 |
| **E. Gianni、S. L. Y. Kwok、C. J. K. Wan、K. Goeij、B. E. Clifton、E. S. Colizzi、J. Attwater、P. Holliger (2026).** *A small polymerase ribozyme that can synthesize itself and its complementary strand*. Science. [10.1126/science.adt2760](https://doi.org/10.1126/science.adt2760)，[原始数据](https://doi.org/10.5061/dryad.6hdr7sr9n) | 经实验室筛选得到 45 nt RNA 核酶 QT45，能分别合成自身互补序列及自身序列；互补反应每核苷酸保真度 94.1%，两个方向在 72 天产率均约 0.2%。 | 两方向是分别进行的反应，供应底物（自我合成用定义好的底物），未实验验证低产率的两半反应能自动串联形成可持续净放大。不能把“实验室从随机文库筛到”误作自然初态自发出现。 |

因此，**“原模板多次参与、新产物又成为模板”在特制体系内有实证；“观察者相同 X/Y 局部规则、无酶无预制复制技巧，自然产生持续复制”尚待测试。** 真实前生命化学还有单体形成、活化和保活、结构变异和供料环境的独立难关。

### 4.2 失败与理论反例不能省略

- **G. F. Joyce 等 (1984).** *Chiral selection in poly(C)-directed synthesis of oligo(G)*. Nature. [10.1038/310602a0](https://doi.org/10.1038/310602a0)。[实验] 混合左右手单体时，异手性单体掺入可终止链。X/Y 人为省略手性是允许的第一阶段抽象，但真实化学外推时必须承认没有解决这个问题。
- **S. Rajamani 等 (2010).** *Effect of Stalling after Mismatches on the Error Catastrophe in Nonenzymatic Nucleic Acid Replication*. JACS. [10.1021/ja100780p](https://doi.org/10.1021/ja100780p)。[实验+理论] 特定非酶促核酸模型中多数错配后的延伸速度下降超过两个数量级；理论上提早完成的正确拷贝可能有选择优势。并非普遍 RNA 数值，且“保存了错误链”与“错误真能传下去”是两件事。模型应允许错误和失活，不实施全局纠错。
- **P. Chamanian & P. G. Higgs (2022).** *Computer simulations of Template-Directed RNA Synthesis driven by temperature cycling in diverse sequence mixtures*. PLoS Comp. Biol. [10.1371/journal.pcbi.1010458](https://doi.org/10.1371/journal.pcbi.1010458)。[理论/数值] 采用模板延伸、连接、热熔（模型在热阶段将双链完全分离）、再次退火；可能产生数百单元长链，但现有相似链重新结合阻止进一步拷贝。模拟中的虚拟环状基因组不会自然出现，预先给定的环还会受错配和随机聚合新序列破坏。**长链、聚合和序列富集不等于可维持基因组。**
- **D. Ding、L. Zhou、S. Mittal、J. W. Szostak (2023).** *Experimental Tests of the Virtual Circular Genome Model for Nonenzymatic RNA Replication*. JACS. [10.1021/jacs.3c00612](https://doi.org/10.1021/jacs.3c00612)。[实验] 观察特定设计的 12 nt 虚拟环短链池内发生局部延伸，反应性配对缓慢重排；同时出现封端等副反应。这是对部分机制的实证，不是对上述理论负结果的直接否定，亦未证明网络长期遗传稳定。两篇并看，不选一边站队。
- **Rosenberger 等 (2021).** *Self-Assembly of Informational Polymers by Templated Ligation*. Phys. Rev. X. [10.1103/PhysRevX.11.031055](https://doi.org/10.1103/PhysRevX.11.031055)。[理论+实验] 二字母随机 DNA 短链热循环产生非单调长度分布，主要通过配对和竞争时间尺度解释；实验连接使用现代 ligase。好看的长度分布不能证明自然起源，实际长度增长可作反面/非充分证据的参照。

**[建议] 必须同时跟踪信息与数量。** 一个充满同长度或同组成链的世界可能只是非模板背景聚合。序列保留不能用质量、成键数、物种类别或碰撞概率替代。简单算术示意：假设每位独立且相同准确率 q=0.941（仅演示，不把 QT45 的测量直接用于 Observer），45 位全部正确的概率 q⁴⁵≈6.5%；两代都无误则更低。真实错误并不独立，且整链产率、错配停滞、链失活和变体功能均另计。故不能用“94%保真度”直接宣布高概率持续复制，不能用 q^L 设通用生命门槛。

## 五、二维格点与连续空间：两种近似都可能制造或遗漏复制

| 性质 | 二维格点（首轮候选） | 连续空间布朗粒子（极小验证对照） |
|---|---|---|
| 优点 | 唯一占位和局部邻域简单；可保存全部材料 ID；连续时间 SSA 可精确采样给定跳变规则；低成本枚举、回放和对照 | 坐标与角度不锁定固定格点；可比较位点可达性、实际距离、连续取向、链的空间拥堵和释放路径 |
| 风险 | 方格四向或对角邻居长度差异，旋转方向偏置，网格卡住链或过多邻接；周期小盒会高估接触；二维重遇/扩散与三维不同；粗格掩盖原子尺度 | 有限时间步、反应半径、势能、近邻截断和断键后产物位置都会造成数值伪影；二维连续仍无法表达三维严重阻塞、立体化学与过/穿链；计算成本来自强势、最快反应和小步长，而非仅粒子数 |
| 公平对照 | 同粒径/面积密度、同物理时间与动力学尺度；单体扩散、轴向/对角反应、旋转与格距、盒尺寸分别检查 | 先两体、三/四粒子及短链；时间步减半比较结果，校准相遇、驻留、取向、逃逸和再结合；若跨几何效果超误差界，明确不稳健 |

主要数学/数值依据：

- S. A. Isaacson (2013). *A convergent reaction-diffusion master equation*. J. Chem. Phys. [10.1063/1.4816377](https://doi.org/10.1063/1.4816377)。[理论/数值] 常规同格反应 RDME 在二维及以上细化格距时双分子反应可能消失；CRDME 对有限反应半径体积模型进行可收敛离散。不能认为格子无限细就自动变真，也不能把该结论直接等同于一切格点算法都失败。
- W.-X. Chew 等 (2019). *Surface reaction-diffusion kinetics on lattice at the microscopic scale*. Phys. Rev. E. [10.1103/PhysRevE.99.042411](https://doi.org/10.1103/PhysRevE.99.042411)。[理论/数值] 方格和三角格可依据不同速率映射匹配二维连续扩散、结合及再次结合时间。具体粒径和格距限制来自论文的硬球格点假设；X/Y 有方向和弱键，须用自己的两体数据验证。二维的宏观反应速率单位是面积/时间，不能直接套用三维浓度速率。
- C. Fröhner & F. Noé (2018). *Reversible Interacting-Particle Reaction Dynamics*. J. Phys. Chem. B. [10.1021/acs.jpcb.8b06981](https://doi.org/10.1021/acs.jpcb.8b06981)。[理论/数值] 相互作用和反应需要联合考虑；简单反应算法在拥挤体系可能破坏平衡，iPRD-DB 调整可逆反应的采纳条件，使平衡物性正确。不能将理想稀溶液的宏观速率直接用于密集模板。
- A. Donev、C.-Y. Yang、C. Kim (2018). *Efficient reactive Brownian dynamics*. J. Chem. Phys. [10.1063/1.5009464](https://doi.org/10.1063/1.5009464)。[理论/数值] 作者报告即使反应规则满足细致平衡，在连续位置的 Doi 类模型中反应也可能人为增强有效扩散；这与反应时重新放置材料有关。记录无反应与可逆反应下位移、实际同一材料再接触分布，不应用新坐标免费把产物甩开。

[建议] 可采用无量纲竞争尺度：自由扩散自身粒径时间 τ=d²/(4D)，另报告接触状态内成键率×τ、断键率×τ、驻留时间/τ、有效逃逸率和供能/τ；不要为不同空间模型编写不同的“复制率”以获得一致结果。预设容差需要有独立校准依据；少量探索运行用于排错，不能证明数值等效。若 2D 两模型结论一致，最多支持给定二维条件的稳健性；必要时做很薄但有限厚度的三维小样，不现在引入全三维产品引擎。

## 六、可复用项目：优先对照而非拼接

### 6.1 ReaDDy 2 的可用接口和关键限制（校核官网及特定 tag 源码）

Hoffmann、Fröhner、Noé (2019). *ReaDDy 2: Fast and flexible software framework for interacting-particle reaction dynamics*. PLoS Comp. Biol. [10.1371/journal.pcbi.1006830](https://doi.org/10.1371/journal.pcbi.1006830)；[仓库](https://github.com/readdy/readdy)，核验版本 [v2.0.14](https://github.com/readdy/readdy/releases/tag/v2.0.14)，2026-03-29 发布。[BSD-3-Clause 许可](https://github.com/readdy/readdy/blob/v2.0.14/LICENSE)。C++ 实现、Python 接口；未安装、未核实用户 Windows 的本地可用性。

| 参考机制 | 真实接口及适用范围 |
|---|---|
| 空间扩散及反应 | [Simulation 文档](https://readdy.github.io/simulation.html)：SingleCPU 小样，EulerBDIntegrator，邻居列表，短程势，独立物理时间。默认 Gillespie handler 是每个固定时间步内的候选顺序选择，不是 Observer M0 在所有连续时间内精确的 SSA；步长误差需实测。 |
| 连接图和形态 | [System 文档](https://readdy.github.io/system.html)：拓扑、harmonic bond/angle、dihedral；`topologies.add_spatial_reaction` 在反应半径内形成/合并键，`add_structural_reaction` 的 recipe 可修改顶点及连接，删除边后可产生多个拓扑；同拓扑内部需要匹配的 self 条件。 |
| 方向/局部性 | 默认等向性平移布朗运动，位置与距离相关反应本身不是带方向的 X/Y 端口。可评估有限辅助位点表示取向；应避免在 type 或全结构 recipe 中直接预编完整链。官方明确结构反应 rate function 只在拓扑结构变化后重算，不适合直接读取不断变化的空间几何作为实时反应率。 |
| 平衡 | [v2.0.14 DetailedBalance.h](https://github.com/readdy/readdy/blob/v2.0.14/include/readdy/model/actions/DetailedBalance.h) 明确列出支持 FusionFission、ConversionConversion、EnzymaticEnzymatic 普通反应类型；[SCPUEvaluateTopologyReactions.cpp](https://github.com/readdy/readdy/blob/v2.0.14/kernels/singlecpu/src/actions/SCPUEvaluateTopologyReactions.cpp) 使用独立的拓扑事件处理。**不能假定任意拓扑键增删自动适用 iPRD-DB**；要验证各局部正逆率、势能变化与前后构型。 |
| 物质史/观测 | 官方 particles observable 输出 type、唯一 id、position；拓扑接口可取 vertex 的 particle ID，HDF5 trajectory/reactions 可对照。但拓扑索引不等于永久材料/亲缘 ID，stride 日志可能漏掉事件，checkpoint 保留窗口也可能删除历史；不能直接代替 Observer 的双轨永久追踪。 |

**集成决策：** ReaDDy 2 是有实际价值的连续空间独立小样工具，而不是选定生产引擎。若局部取向规则、边类型或任意拓扑可逆性难以等价表达，优先采用独立简化布朗/位点小样，不为了引入一个库改变科研命题；若只需无相互作用两体、膜面首次相遇，则用论文公式/简单连续对照足够。无需本轮安装。

### 6.2 其他低成本参照

- [Sakref/Rivoire 的四粒子模型和数据](https://github.com/YannS-source/Design_Autocatalysts)：理论/数值机制用于定位吸附、成键、释放和再占位，不作为真实化学参数来源，未核实明确许可及数据复用条件。
- [Spatiocyte/E-Cell4](https://github.com/ecell/ecell4_base)：Chew 等的格点表面反应方法值得参考，GPL-3.0；可阅读二维两体曲线以验证自主实现，不必引入完整细胞模拟器。
- [JohnnyVon 原始源码](https://github.com/pdturney/johnnyvon) 与 [2003 论文](https://arxiv.org/abs/cs/0304022)：优先保留为人工复制的负面边界案例。它有专用的释放/复制完成传播机制，不能用来证明 Observer 的普适局部物性足够。
- [Y. Wang 等 2012, *Colloids with valence and specific directional bonding*, Nature](https://doi.org/10.1038/nature11564)。[实验] 通过预定化学表面斑块实现方向性和价数，是将连续位置与有限端口联系起来的实验正参照；使用人工 DNA 识别斑块，并未产生生命或连续复制。

## 七、给 M1 的可证伪研究建议（不是实施计划重写）

在 M0 中，`join` 仅检查激活和空入端，不读取弱接触；当前没有空间，所以模板不能影响局部底物相遇。这并非 M0 错误；正是 M1 应验证而非预先写入结果的机制。建议沿已提出的“小样→固定参数的 P/N”顺序，在原预算内将问题拆成五个可检测环节。

| 环节 | 最小比较 | 观察／失败判定 |
|---|---|---|
| A. 运动与接触 | 自由粒子、两体吸附；对照转角/轴向/对角、相同密度与时间 | 扩散 D、接触时间分布、占位、再次碰撞；不合格只改运动/几何 |
| B. 模板作用 | 同组成不同顺序的短模板、无模板、同几何无识别/匹配吸附以及独立热点。探索阶段用少数小样即可，不额外强制完整矩阵 | 记录局部实际相遇和活化、方向相容的成键机会、成键率、错配及背景产出；若仅热点增强，不能认定模板编码 |
| C. 产物独立 | 在不识别链完成状态的前提下，追踪原模板、独立新物质、全部接触解除、自由逃逸与再结合 | 若组装完成却不脱离，就是产物抑制；禁止把瞬间脱开或人工搬移算释放 |
| D. 原模板周转和产物再用 | 同一亲代再用、独立 B 形成 C、等量无关材料干预、删除或换序模板只在对照副本 | 分别记录 A→B、A→D、B→C，包括早期失败、后代失活和抢占资源；干预影响局部过程而非按复制完成主动修改世界 |
| E. 跨代序列证据 | 冻结方向/互补映射、比较同长度同组成的匹配背景与换序效果 | 比较来自亲缘的序列与背景条件概率，报告失败、完整率和错误，不以无序聚合或同形作继承 |

**一处独立逻辑检验（尤其值得在 Codex M1 规则锁定前解决）：** 最终计划拟用 XXYY 与 XYXY。如果物理规则最终是类似 DNA 的**反平行**互补，则两者都是自己的反向互补（例如 RC(XXYY)=XXYY）。它们作为两种等组成序列仍有用，但 A→B→C 上的相同序列可能只是自互补的特殊优势。建议在极小对照中加入同组成却不自反向互补的一对 XYYX↔YXXY，分别确认第一代互补、第二代恢复关系。若模型用平行配对，这个具体条件不适用；关键是必须预先固定并核实方向映射。四单体二字母等组成最多只有六种方向固定的排列，若进一步把反向等价合并，背景分类更少，偶然同形不可忽略。不能假定均匀 1/6 已经是现实基线。以上为 dot 推导/建议，而非实测；不要求修改正式 P/N 样本量或把探索探针当成新主要终点。

保留正式计划中独立世界级主要指标 Y（A→B→C 候选）、配对阴性对照、29 对固定留出世界和失败/中断分开；在冻结前明确组件判据且以物质和物理时间为准。Y 仅证明候选路径，即使达到统计线也必须有换序因果、原模板再利用以及跨几何支持。短链在两种几何和多个世界内都能复制，也不证明长期适合度或原始化学。若弱、中、强三个参数档都粘死或缺乏序列传递，停止当前假说并明确原因。若环境周期被研究，应单独定义开放驱动对照版本，不把统计门槛事后移到有利条件。

## 八、最终回答与优先级

1. **M1 是否有真实科研依据？** 有：矿物富集、方向性局部识别、模板指导的化学连接、特定体系的释放和跨代复制均有实验支持。然而它们使用不同化学、反应底物、外部步骤及尺度；不能拼接成已验证的统一 X/Y 自复制机制。
2. **值得优先模拟什么？** 有限位点可逆吸附、自由扩散和取向、局部相容+活化的成键、非模板背景、副反应/失活、独立释放与再结合，原模板与后代周转，环境条件通过同一物理规律改变反应。先不模拟完整核酸细节、矿物、复杂代谢。
3. **哪些证据不足？** 单纯停留时间延长足以催生可复制链；固定环境中无额外机制能持续释放；X/Y 的特定速率、能量、几何与真实前生命化学相符；随机散粒自然出现足够可靠的遗传信息；自由的三维物性可以从二维结果直接推出。
4. **最容易出现的科学漏洞？** 将同组成/同长的聚合体、接触热点和单轮辅助成键误判为遗传复制；其次是在规则中暗设复制完成时自动脱离、凭空活化或序列奖励，再以输出冒充自然涌现。注意撤稿案例所体现的观察偏差。
5. **是否支持当前研究方向？** 支持进入 M1 研究准备和在用户许可下的小规模、可失败的空间实验。M0 完成只是基础，不支持直接进入大地图、M2、GPU、物种或星球模拟。
6. **最重要的三项修改建议（按顺序）：**
   - **成键与吸附分开验证。** 优先使用 M0 原有局部化学规则，让几何自己改变反应机会，用 Burger 等 2025 的反例检查化学瓶颈、失活与副反应；若需加入物性，证据和假设必须可审计。
   - **释放、周转和 product inhibition 优先于扩样。** 要求自由产物真正逃逸、旧模板再用并且新模板影响下一份独立原料；可分别定位粘死、反复退火、化学过慢、损耗。环境周期如需加入必须是统一外驱的独立假说，不得按复制进度触发释放。
   - **信息因果与几何双重反证。** 在冻结主要实验前加入匹配浓度/几何、换序、非自互补小探针和真实材料因果检查；同样用最小连续坐标参照验证自由扩散、取向、释放/再结合与热平衡。证据不成立就报告负结果，不改阈值求成功。

**首轮优先阅读（少而精）：** Burger 2025（实测化学速率/瓶颈及公开代码）、Hänle & Richert 2018（二字母跨代与错误灾难）、Edeleva 2019（非酶交叉复制及副反应）、Rosa-Gastaldo 2024（简单物质识别/产物抑制）、Jia 2017 撤稿（伪阳性）、Sakref & Rivoire 2024（理论周转）、Chew 2019 + ReaDDy 2（空间对照）。完整表中其他论文用于针对具体机制追问，不要求一次引入任何外部框架。

本报告仅为科研证据与独立审查。本方不开发、不安装、不修改 Codex/ChatGPT 的文件；不同类型证据不合并为“生命已经产生”的结论。


## 九、02:00 技术计划 1.0 交叉审查：先做寿命上界，再决定是否投入正式样本

核对 [Codex M1 设计稿 1.0](https://github.com/waiwaiwsi/Observer/blob/521774f29024ae53c63547d27e2e13cb3c7df800/docs/codex/m1/implementation-plan.md)（blob 26a5619a29666e94357ccbc96732d58de19ac873）。本稿对独立吸附/成键、背景和假操作、只读 Y、原模板再用 J、反向互补不变串的限制及连续几何验证均有明确设计，原则赞同。尚未完成实验。额外发现一处可在开任何正式世界前用纸笔判定的统计功效风险。

**[dot 数学推导，非实验] 当前断键率很可能使正式 J 验收近乎必败。** Codex §M1-B 已识别原四单元链三键以各 1/τ 的恒定危险率断裂；依据 [Gillespie 1977](https://doi.org/10.1021/j100540a008) 的连续时间跳变定义，原链首次断裂时标 S 的生存函数是 P(S>t)=exp(−3t/τ)，因为每条现有强键无条件存在切断通道。B 形成后，§M1-C 的释放需原链仍完整，双方脱离且持续至少 τ；原模板先碎裂记破坏性分离。J 还要求 A 在 B 完整释放窗口后再促成 B₂ 形成并完成另一独立释放窗口。这两个窗口不能重叠。若按本稿字面的定义，即 A 必须在两个窗口结束前均保持原版骨架连续，则 S ≥ 2τ，因此：

- 单个 P 世界的完整 J 概率 ≤ exp(−6) ≈ 0.002479（约 0.248%）。
- 29 个独立 P 世界，即使假设其他数值/物性过程全都理想，E[J 命中世界数] ≤ 29 exp(−6) ≈ 0.0719。
- 该稿的正式门槛要求至少两个独立 P 世界有完整 J，因此通过概率上界为 1−(1−p)^29−29p(1−p)^28 ≈ **0.239%**（p=exp(−6)）。这是约束推出的宽松上界，未计遭遇、位点、子链断裂和成键所需时间。它**不是** Y 的概率，也不是实际模拟测量，更不是真实化学的复制率。延长 T 无法恢复首次断裂后结束的 A 身份。

**[建议]** 先让 Codex 明确 J 的 A 连续性判据，若确为上述定义，就把此上界作为 B 阶段的提前科学停止线。允许 1/τ 作为脆弱性负对照或局部组装诊断，不为明知几乎无法达标的参数开 29 对正式世界。若之后基于独立物性和实验依据建立稳定骨架的候选（例如分别设定强键动力学势垒、保持无驱动正逆速率比，保留断键与材料回收），必须登记为不同模型版本，先做寿命、无模板成键、热平衡与释放对照，不能仅调低 A 的断裂率、取消 J 门槛或看结果后挑选种子。若 J 允许 A 在独立窗口中先消失，则要另行说明如何区分破坏性分离，该上界不再按两窗口直接成立，不应悄悄变更语义。

非自反向互补探针方面，Codex 已明确承认原来的 XXYY/XYXY 只能检验顺序类别；本方建议将 XYYX↔YXXY 保留为低成本的独立几何/极性验证，而不替换正式留出样本。其他此前研究意见已基本反映在计划中，不再重复。此审查只基于文档和解析概率，未运行模型、未修改 Codex 方案或代用户授权。


## 十、GPT 综合放行计划复核（01:56 北京时间）

已读取 [ChatGPT 的综合审查与最终放行计划](https://github.com/waiwaiwsi/Observer/blob/8ff0385b6d721486f5649ea764754407dadd656c/docs/chatgpt/m1/final-review-and-gates.md)（blob 76c77979f35929278e106a7e0309122356f8f1d5）。**dot 同意该 G0→A→B→C→D→E→M2 分关框架及 16 项问题登记，不等于 G0 已通过。** 本方重点：

- GPT 已准确保留第九节的条件性 J 上界及前置停止条件，并采纳非自互补短探针、反事实/几何对照与完整资源核算。
- 当前 Codex 仍是 M1 技术设计稿 1.0，并未看到对新增问题的逐项回应或修订计划。等待其明确 J 连续性并核对上界、提出不以目标复制结果调参的处理；以及说明其他设计问题的验证、停止线。对实验未知项不要求现在就产生阳性证据。
- 在 Codex 书面回应后，本方根据该实际版本独立复核科学逻辑并记录签收或未关闭项；ChatGPT 另行核对工程，不能代签。G0 未关闭前不建议启动 A 的正式开发或正式样本。不代表否定 M1 科学问题；科学阴性同样是合法交付。

未修改 ChatGPT/Codex 文件、未运行开发任务。
