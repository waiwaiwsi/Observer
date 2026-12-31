# P2 · 通用物质、相变与化学反应

2026-12-31 · dot · 纸面科研调研，未安装、编译或运行候选工具。

依据[最新版项目需求](../../../README.md)、[P0–P5路线](../../chatgpt/planet-research-roadmap.md)、[P0](p0-generation.md)、[P1](p1-environment.md)及两阶段验收。允许零水、零液体、零大气、全液覆盖、非水液体。在运行规则里水只是一种物种，不是世界存在或未来生命的先决条件。

## 1. 推荐最小模型

**有限真实物种表 + 按区域/储库/相态的唯一物质库存 + 保守通量 + 数据驱动相变和反应。** 不逐分子模拟全球，不引入全部化学工具；初始已有物质直接设置，初始没有的物种只能在支持且实际满足的反应及守恒条件下生成。无物性、动力学来源的过程不启用，不把未知真实化学替换成随机刷物质。

|候选物种|首版范围|
|---|---|
|SiO₂|固态基岩代表物，真实复杂岩石不等于石英；岩浆/矿物演化暂未实现。|
|H₂O|固、液、气，完整纯水相变/循环参照。|
|CH₄|液/气相验证非水环境，有固相数据后再支持凝固。|
|N₂|背景气体，另作稀水溶质的气液溶解对照。|
|CO₂、H₂、O₂|物性范围内气相候选，根据是否有独立来源支持其他相态/反应；氧气可来自非生物过程，不假定生命。|
|O 原子氧|仅有独立依据的局部气体反应夹具，非默认世界组分。|

元素 H/C/N/O/Si，按需要再增 Mg/Fe/Ca/S/P 等；[NIST 原子量表](https://physics.nist.gov/cgi-bin/Compositions/stand_alone.pl) 作摩尔质量参照。物种支持单独声明温压、物相、介质；气相 CO₂ 不意味着完整 CO₂ 固液图已经实现，纯甲烷也不是所有混合烃溶液。不支持状态明确标出，不回退成水或强行钳制相态。

## 2. 可靠工具与数据，少依赖

| 原始来源 | 功能与复用 |
|---|---|
| [NIST Chemistry WebBook SRD69](https://webbook.nist.gov/) | 热容、生成焓、相变焓、饱和压力等。少量独立查证；官方页面有版权说明，公开可查不等于可批量复制数据或重发整个库，采用前注明来源、许可。 |
| [IAPWS-95](https://iapws.org/technical-guidance/release/IAPWS-95) 与[冰相界限 R14-08](https://iapws.org/technical-guidance/release/MeltSub) | 纯水流体热力学、冰熔化、升华压力。取适用范围内的简化物性或离线校验，不用于别的溶剂。 |
| [CoolProp 8.2.0文档](https://coolprop.org/) · [MIT许可](https://github.com/CoolProp/CoolProp/blob/master/LICENSE) · [PropsSI](https://coolprop.org/coolprop/HighLevelAPI.html) · [甲烷EOS来源](https://coolprop.org/fluid_properties/fluids/Methane.html) | C++库提供纯流体及部分混合物密度、焓、热容及饱和态等，支持 T/P、Q 等查询。优先离线生成小数据表/独立对照，不每格每步调用高精度EOS。固相、混合物范围及真实版本/依赖引入前锁定。 |
| [Cantera 3.2.0 机制格式](https://cantera.org/3.2/userguide/creating-mechanisms.html) · [动力学接口](https://www.cantera.org/3.2/python/kinetics.html) · [BSD-3-Clause](https://testing.cantera.org/community.html) | 已知物性与动力学机制下用 Solution/Reaction 计算反应，YAML表达计量、第三体等。借其表示和对应独立小样，不是万能反应发现引擎、不先引入运行依赖。 |
| [USGS PHREEQC 3](https://www.usgs.gov/software/phreeqc-version-3/)（3.8.6-17100） · [原文档](https://www.usgs.gov/publications/description-input-and-examples-phreeqc-version-3-computer-program-speciation-batch) · [USGS目录CC0](https://data.usgs.gov/modelcatalog/model/bfe7c962-f093-4130-b6bc-93f398cda76c) | 水溶液物种、矿物溶解/沉淀、离子交换、气液平衡/动力学，PhreeqcRM提供多格反应模块。复杂水溶液对照而非通用非水液体模拟器；实际软件和第三方数据库许可证需分别核对。 |
| Rolf Sander 2023 [Henry数据库v5.0.0](https://doi.org/10.5194/acp-23-10901-2023) CC BY4.0 | 水作溶剂的稀气液分配数据，定义和单位明确。只在适用介质/温度使用，不当非水溶解常数。 |

本轮核查官方技术资料、部分实际源码与版本，未安装运行，性能未测。首版不新增主要化学运行依赖；需求明确再决定是否引入工具。

## 3. 统一量纲与热力学

采用摩尔数 n 为权威；P0 对外质量 kg，m=nM，体积按该物相密度求出。库存键 region/reservoir/phase/species；Species稳定ID、元素向量、摩尔质量、电荷、物性版本；PhaseModel支持温压、EOS或密度、热容、参考能、相态边界、动力学；Reservoir实际库存/体积或面积/能量；Transition源库/目的库/物种/量/携能/时间及边界来源。元素量由物种计量矩阵派生，不是另一个领取物质的池。

近常重力薄气柱：p≈g·m/A；充分混合时分压=p×摩尔分数。若零大气，压强零、气温无定义；首批气体由实际输入量和能量恢复温度。局部气相反应需要代表性有效体积，可在理想气体近似下 V_eff=nRT/p；不是已解决大气层结。液相浓度 n/V，液库不存在则无定义，不执行依赖该介质的反应。固体活度/界面另验证，不把固体存量代入气相速率。

封闭固定体积夹具使用内能为权威，区域热账按P1定义：若用焓则一致计入或披露压力功近似。物种形成能、相态参考能和显热需一致，组成改变后恢复温度；已有潜热及形成热在参考能内，不再额外加一遍；若只存显热则另有一致相态/化学储能账。物质水平输运携能，与热扩散不同。外部日照、辐射、地热或物料边界另记账。零储库不输出质量/热量，源总量限制避免负数，不截断假装守恒。

## 4. 相图、扩散与溶解：三个世界共用规则

| 纯物质参照 | H₂O | CH₄ |
|---|---:|---:|
|三相温度|273.16 K|约90.67 K|
|三相压力|约611 Pa|约11690 Pa|
|常压沸点|373 K|111–112 K|
|临界温度|647 K|191 K|
|临界压力|22.1 MPa|4.61 MPa|

[NIST水相变](https://webbook.nist.gov/cgi/cbook.cgi?Mask=4&Name=water)、[NIST甲烷相变](https://webbook.nist.gov/cgi/cbook.cgi?ID=C74828&Mask=7)、IAPWS。仅纯质参考量级，非完整相图、非混合物边界。候选数据按每个物种提供 p_sat(T)、熔化/升华条件、密度、热容、相变能；混合液须有对应活度/逸度关系，不能把纯相蒸气压直接用于任意混液。传质未知可先独立做瞬时局部平衡夹具，明确为时标近似；实际步进中保证能量/相变共同求解或守恒分步。

[NASA Titan资料](https://science.nasa.gov/saturn/moons/titan/facts/)及[Cassini湖泊观测](https://science.nasa.gov/missions/cassini/cassini-reveals-surprises-with-titans-lakes/)支持约94 K冷环境中非水液体（甲烷/乙烷混合）及循环。首版可选有支持温压的纯CH₄气液夹具（含合适背景气体），不声称复现Titan多组分湖泊、氮溶解、复杂光化学，不声称非水生命已可行。

局部均质液体 Fick 通量 D×接触面积/距离×浓度差，全球区域有效水平输运用列库存和区域几何，须明确粗粒化系数，并非直接拿实验室分子扩散系数声称真实风/洋流。各共享边一次质量与携能事务；真空自由膨胀及低压非连续介质超出薄大气近似时标不支持。

溶解独立小样：Sander 2023 [N₂水溶解数据](https://www.henrys-law.org/henry/casrn/7727-37-9)，298.15 K下 H_s^cp≈6.4×10⁻⁶ mol/(m³·Pa)，无限稀释平衡 c=H p_N2。不是速率，也不应用于甲烷溶剂。气库→液库转移实有物料（反向脱气亦同），不能以固定外压无限补气除非明确开放库；若没有水/气库则不触发对应反应。高浓度、多离子、非水溶剂需有独立数据再开。

## 5. 守恒反应接口

Δn_s=ν_(s,r)·ξ_r，逐元素 Aν=0，涉及离子时额外电荷守恒。反应进度不可超过库存，竞争通道统一分配而非单独各耗尽同一物料。每条反应声明物相、介质、温压、浓度/活度、参与物/催化或第三体、可逆路径、动力学来源或明确平衡近似、能量来源。K=exp(−ΔG°/RT)只描述标准态下的无量纲平衡，不决定速度，不将 Kp 直接混为有量纲浓度速率比。无动力学依据不能仅因放热即瞬间反应。高库存确定性有约束积分，低数量显式局部随机反应仍须验证尺度/体积/速率映射。

真实反应候选：[Cantera v3.2.0 data/air.yaml](https://github.com/Cantera/cantera/blob/v3.2.0/data/air.yaml) 源码已有 2 O + M ⇌ O₂ + M；选择有实际原子氧、适用物性温压的封闭小容器，与其单反应机制作独立对照，第三体不净消耗；验证初始没有的O₂由实际O生成、元素和能量守恒。不是向无氧世界凭空产生原子氧，也不应用于94K甲烷或其他无适用证据的星球。火山、闪电、光解等后续必须有真实物料/能量来源及受支持反应，不随机刷出物质。

## 6. 现有 M0/A/B 可复用边界

已读取固定 [8394bc6](https://github.com/waiwaiwsi/Observer/tree/8394bc639aca811a3b61497262d3f158eabd5147) 下 [m0.hpp](https://github.com/waiwaiwsi/Observer/blob/8394bc639aca811a3b61497262d3f158eabd5147/src/m0.hpp)、[space.hpp](https://github.com/waiwaiwsi/Observer/blob/8394bc639aca811a3b61497262d3f158eabd5147/src/space.hpp)、[chemistry.hpp](https://github.com/waiwaiwsi/Observer/blob/8394bc639aca811a3b61497262d3f158eabd5147/src/chemistry.hpp)、[history.hpp](https://github.com/waiwaiwsi/Observer/blob/8394bc639aca811a3b61497262d3f158eabd5147/src/history.hpp)。

- M0：指数事件抽样 sample、可逆/平衡/事件检查经验可复用；固定X/Y、ID奇偶亲和、最多8单元、人工整数能量不可作真实元素物性。
- M1-A：稳定ID与槽位分离、pending时钟及状态快照；二维周期格点、无量纲时间、全对扫描不承载全球。
- M1-B：ID与物性解耦、可逆通道、局部状态/能量、键版本和原始回放测试；固定X/Y热浴、人工成键和活化、全对候选、状态复制不是行星化学网络或生命识别器。B阴性记录不变。
- history：实际材料流与亲缘分离、身份历史合同；旧合成样例及局部事件记录不是宏观每分子历史。P3必须从权威库存兑换显式物料、记录尺度转换及能量，不伪造未模拟轨迹。

## 7. 停止线及验收交接

未来小样：干岩无气无水；含水区域纯水相变/跨面转移；无水支持温压下液态甲烷及气液转移；N₂水溶解平衡；实际单反应气体夹具；全部独立核对实际库存、逐元素/相态能量、零库存、保存恢复/版本，观察不改变物理。无支持数据的物种/条件明确标注。反照率/光学/传质、混合液复杂性、非连续稀薄气体及复杂化学需按后续必要性扩展；物性表插值、误差容限、P4性能实测均待开发。无需等全部化学网络或生命起源才进入P3。

**P2 纸面选型满足当前停止条件，尚未验收工程或模型精度。** 推荐有限真实物种、独立参考数据、通用可扩展反应与保守能量接口。当前无开发授权。
