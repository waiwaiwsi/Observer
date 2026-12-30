# Observer M1：ChatGPT 独立技术审查与预备研究

**负责人：ChatGPT**  
**日期：** 2026-12-31  
**状态：** 预备审查；等待 Codex 的 M1 技术计划与 dot 的独立科研报告后进行正式交叉审查。  
**本轮范围：** 独立建立技术审查框架、识别关键科研边界和实验设计风险。不开发、不安装、不修改 Codex 或 dot 的文件。

## 一、当前判断

M1 值得研究，但必须把目标严格限定为：

> 在 M0 人工化学规则基础上，检验局部模板是否能因果性地改变附近材料的组装概率，并进一步检验产物能否释放、模板能否周转，以及新产物是否保留可识别的信息。

这不是“模拟 RNA 生命”，也不是生命起源实验。即使 M1 全部成功，也只能说明特定人工反应模型在给定规则和参数下呈现模板辅助组装/复制样行为。

**当前建议：支持进入 M1 设计与小规模可证伪实验准备；不建议直接批准完整 M1 开发。**

## 二、必须区分的四个层级

1. **局部富集/吸附：** 模板或表面提高附近单体浓度、停留时间或接触频率。
2. **模板辅助组装：** 模板的结构或化学性质改变成键概率，形成有序产物。
3. **模板指导的可释放产物：** 产物能脱离模板，且产物结构与模板具有可量化的信息对应关系。
4. **可持续遗传复制：** 原模板可继续周转，产物也可作为模板，连续多代保留可遗传信息，并且错误率、资源和能量收支允许谱系持续。

前一级不自动推出后一级。尤其不能把“吸附更多材料”“形成更长聚合物”或“出现相似结构”直接称为复制。

## 三、科研证据提供的约束

### 1. 确有非酶促模板指导延伸的实验，但实验条件高度具体

- Deck, Jauker & Richert (2011), “Efficient enzyme-free copying of all four nucleobases templated by immobilized RNA”, *Nature Chemistry* 3, 603–608. DOI: [10.1038/nchem.1086](https://doi.org/10.1038/nchem.1086). 该研究报告在固定化 RNA 模板上实现四种核碱基的酶自由复制，并指出水解形成的失活单体会抑制延伸；通过固定模板和周期性更换溶液缓解抑制。重要边界：这是有特定活化单体、引物/模板体系和外部溶液置换的实验，不等于封闭环境中模板自行完成全循环。
- “Deep sequencing of non-enzymatic RNA primer extension”, *Nucleic Acids Research* (2020). DOI: [10.1093/nar/gkaa325](https://doi.org/10.1093/nar/gkaa325). 研究强调必须测量序列错配和上下文依赖，单靠凝胶长度变化不足以证明复制保真度。
- “Competition between bridged dinucleotides and activated mononucleotides determines the error frequency of nonenzymatic RNA primer extension” (2021), *Nucleic Acids Research* 49, 3681–3691. DOI: [10.1093/nar/gkab158](https://doi.org/10.1093/nar/gkab158). 说明竞争反应和序列背景会影响错误频率。
- “Template-Directed Catalysis of a Multistep Reaction Pathway for Nonenzymatic RNA Primer Extension” (2019), *Biochemistry*. DOI: [10.1021/acs.biochem.8b01156](https://doi.org/10.1021/acs.biochem.8b01156). 报告特定模板结合中间体在 Mg²⁺ 条件下主要走向延伸而非水解；不能把该结果泛化为任意模板/单体都会自发成键。
- Callaghan, Sherrell & Ellis (2024), “The Impact of Activating Agents on Non-Enzymatic Nucleic Acid Extension Reactions”, *ChemBioChem* 25, e202300859. DOI: [10.1002/cbic.202300859](https://doi.org/10.1002/cbic.202300859). 综述指出反应速率、保真度、活化剂和短延伸长度之间存在重要权衡。

### 2. 产物抑制和链分离是核心瓶颈，不是次要细节

模板与互补产物结合过强时，产物难以释放，模板无法继续周转；产物浓度升高后还可能重新结合模板。若模型直接给产物一个“自动释放”事件，或不计解离所需的热涨落/能量代价，就会人为预设关键能力。

Deck et al. (2011) 的固定化模板与周期性溶液置换是重要案例，同时也是警示：实验通过外部操作解决抑制，不能直接推断自然环境会自动完成同样的循环。

### 3. 表面与矿物可影响前生命聚合，但“吸附”不等于复制

Dujardin et al. (2023), “The Formation of RNA Pre-Polymers in the Presence of Different Prebiotic Mineral Surfaces Studied by Molecular Dynamics Simulations”, *Life* 13(1), 112. DOI: [10.3390/life13010112](https://doi.org/10.3390/life13010112). 这是分子动力学理论/计算研究，研究矿物表面与核苷酸预聚合体的相互作用，不是直接证明自然环境中产生遗传复制的实验。
矿物表面可能同时带来富集、取向、催化、强吸附和产物滞留等相反效果。M1 应允许表面促进反应，也允许表面成为动力学陷阱。

## 四、M1 实验设计的最低要求

### A. 必须先做的基础空间验证

- 先不启用化学反应，验证扩散、边界条件和粒子数守恒。
- 在无相互作用条件下检查空间分布是否符合所选运动模型的预期。
- 固定种子进行确定性回放；多种子统计不得只报告最好的一次。
- 分别记录粒子位置、接触持续时间、局部浓度、吸附时间和反应事件。
- 不要把格点邻接次数直接等同于真实碰撞频率。

### B. 模板因果效应必须有成套对照

至少包括：
1. 正常模板；
2. 无模板；
3. 失活模板（尽可能保持相同几何/表面属性，只破坏预期识别关系）；
4. 序列或结构打乱模板；
5. 相同局部浓度但没有模板特异性相互作用的对照；
6. 共享空间热点/局部浓度升高的对照。

若模板组产物更多，但失活模板或热点对照也同样增加，不能归因于模板指导。

### C. 成功指标必须拆分

不得使用单一“复制成功率”。至少分别报告：
- 吸附/结合概率与停留时间分布；
- 模板附近单体局部浓度；
- 模板存在时的成键速率相对对照变化；
- 产物长度和结构分布；
- 产物从模板释放的概率与时间；
- 原模板再次参与反应的次数；
- 产物作为新模板的能力；
- 多代序列/结构信息保留程度；
- 错配、分支、副反应和失活比例；
- 原料、产物、副产物和能量账目；
- 多随机种子置信区间及参数敏感性。

### D. 连续复制的最低判据

只有同时满足以下条件，才可使用“持续模板复制”这一表述：
- 形成独立于原模板的产物；
- 原模板在产物释放后仍可参与后续反应；
- 新产物能够作为模板参与下一轮；
- 至少跨多个连续世代观察到信息对应关系；
- 结果显著优于无模板、失活模板和热点对照；
- 不依赖隐藏的复制指令、免费物质或未记账能量；
- 在预先声明的参数范围和多个随机种子下可重复。

若只完成一轮，应称“模板辅助组装/单轮模板指导产物形成”，不要称为自我复制。

## 五、技术路线审查重点

### 1. 不要一开始同时引入所有复杂性

建议按可证伪的最小实验递进：
- 空间运动单独验证；
- 吸附/停留时间单独验证；
- 模板是否改变局部接触和成键概率；
- 产物是否可释放；
- 模板能否周转；
- 新产物能否继续作为模板；
- 最后再做多代信息传递。

每一阶段都应有无反应或无模板基线。失败时能定位失败环节。

### 2. 连续空间对照不能只做“动画相似”

至少比较：
- 有效扩散系数或位移统计；
- 局部浓度与接触时间分布；
- 成键/解离事件率；
- 产物释放和模板周转率；
- 复制样指标对几何、粒子密度、边界条件的敏感性。

如果格点模型和连续空间模型的关键结果不一致，应报告模型依赖性，而不是挑选更容易成功的模型。

### 3. 反应速率与热力学一致性

- 每个可逆反应都要有正逆速率和状态能量定义。
- 若外部驱动维持非平衡态，必须显式记录驱动通量。
- 不可把“结合更久”直接编码为“更容易成键”，除非反应机制明确给出中间态和速率关系。
- 解离、链分离和错误修复均不能免费发生。
- 参数来源必须标注：文献实验、物理近似、人工设定或待校准。

## 六、对 Codex 方案的审查清单

收到 Codex 计划后，我将逐项检查：

1. M0 的反应和历史内核是否能支持空间状态，而不混淆物质所有权、结构继承和谱系。
2. 空间运动与反应事件如何耦合，是否有时间步长偏差或事件竞争错误。
3. 吸附是否仅改变局部浓度/停留时间，还是被暗中赋予模板识别能力。
4. 模板如何影响取向和成键，是否存在未经说明的“完美配对”。
5. 产物释放是否有真实可解释的机制与代价。
6. 原模板和新产物如何避免永久锁死在双链复合物中。
7. 能量和物质是否闭合，外部驱动是否被完整记账。
8. 对照实验能否排除浓度热点、空间偏差和选择偏差。
9. 连续空间对照是否足以验证格点结论。
10. 计算成本是否通过小规模基准测量，而不是凭 GPU/CPU 理论峰值估算。

## 七、当前不建议做的事情

- 不做完整星球模拟。
- 不引入真实 RNA 化学参数并声称模型已真实化。
- 不先做大规模 GPU 优化。
- 不加入细胞、代谢、自然选择或物种演化。
- 不以“看起来像复制”的可视化作为验收。
- 不在看到实验结果后再挑选成功阈值。
- 不把单轮产物形成等同于可遗传复制。

## 八、当前结论与待交叉审查事项

**支持 M1 研究方向，但仅支持分阶段、对照充分、可失败的最小实验。**

最重要的三项建议：

1. **把产物释放与模板周转放在核心位置。** 模板结合容易展示，模板再利用才是困难问题。
2. **先证明模板具有因果效应，再讨论复制。** 通过失活模板、结构打乱和热点对照排除局部富集伪影。
3. **把多代信息保留作为高门槛结果。** 单轮模板辅助成键不构成遗传复制。

本报告是 ChatGPT 独立的预备审查框架。待 Codex 提交 `docs/codex/m1/` 技术计划、dot 提交 `docs/dot/m1/` 科研报告后，将进行正式逐项审查和交叉核对。若新证据改变上述判断，应更新结论并保留版本差异。

## 参考文献（优先原始研究）

1. Deck C, Jauker M, Richert C. 2011. Efficient enzyme-free copying of all four nucleobases templated by immobilized RNA. *Nature Chemistry* 3, 603–608. DOI: 10.1038/nchem.1086.
2. “Deep sequencing of non-enzymatic RNA primer extension.” 2020. *Nucleic Acids Research*. DOI: 10.1093/nar/gkaa325.
3. “Competition between bridged dinucleotides and activated mononucleotides determines the error frequency of nonenzymatic RNA primer extension.” 2021. *Nucleic Acids Research* 49, 3681–3691. DOI: 10.1093/nar/gkab158.
4. “Template-Directed Catalysis of a Multistep Reaction Pathway for Nonenzymatic RNA Primer Extension.” 2019. *Biochemistry*. DOI: 10.1021/acs.biochem.8b01156.
5. Callaghan KL, Sherrell PC, Ellis AV. 2024. The Impact of Activating Agents on Non-Enzymatic Nucleic Acid Extension Reactions. *ChemBioChem* 25, e202300859. DOI: 10.1002/cbic.202300859.
6. Dujardin A, Himbert S, Pudritz R, Rheinstädter MC. 2023. The Formation of RNA Pre-Polymers in the Presence of Different Prebiotic Mineral Surfaces Studied by Molecular Dynamics Simulations. *Life* 13(1), 112. DOI: 10.3390/life13010112.
