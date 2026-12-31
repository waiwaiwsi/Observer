# W2 · 有限物质与相变，提交独立验收

代码 SHA [d6f43bf12fb1505040805160cc7b6c1e717602ab](https://github.com/waiwaiwsi/Observer/commit/d6f43bf12fb1505040805160cc7b6c1e717602ab) · [测试及参考输出](w2-tests.txt) · [基线 W1](w1-report.md)

已读 [ChatGPT 签收](https://github.com/waiwaiwsi/Observer/blob/5eb40f35c9bb5807b1d53581a6b0e42e6c67fdf5/docs/chatgpt/planet-w1-acceptance.md)、[dot 复核](https://github.com/waiwaiwsi/Observer/blob/5eb40f35c9bb5807b1d53581a6b0e42e6c67fdf5/docs/dot/planet/w1-acceptance-review.md) 和同版本正式计划 §4。W1 有条件通过，用户授权 W2。Codex 分支 3178b14 的星球工程文件与本机 Git 对象一致，旧套件复跑 29/29，7.95 秒。

## 复验

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\src\planet\build-windows.ps1 -Offline -BuildDir build-w2
$exe='.\build-w2\src\planet\observer_planet.exe'
& $exe wet --matter --n 64 --steps 24 --dt 1800 --out w2-half
& $exe wet --n 64 --resume w2-half/matter.txt --steps 24 --dt 1800 --out w2-day
~~~

使用新目录。保留 W0/W1 原入口，--matter 开启 W2，--resume 隐含开启。恢复时重用相同配置，步长由新命令给出；速度和暂停随文件恢复，可用 --speed、--play 覆盖。phases.csv 是当前唯一可凝物的分相摩尔数，dry 三项全空量。regions.csv 仍为各物种总 mol，depth_m 仅计液体。environment.csv 的 surface_J 在 W2 表示整列地表焓，surface_J_K 为显热容，不可在相变时直接相除求温度。matter.txt 为同版本动态检查点，需同一静态世界重建，不是 W3 完整档案。

## 实施拆分与物理合同

1. world.hpp 和 world.cpp 保留 SiO₂、N₂、H₂O、CH₄ 顺序 ID 0–3 及唯一 mol 总量。元素用原子矩阵推导。matter.hpp/cpp 按 ID、压力选 W2-v1 物性。相分配、液体覆盖、热容和反照率为派生量，不能独立扣减。可凝物仅支持一种纯物质，1 bar 定压封闭相区；蒸气留在本区，不计入背景氮柱。背景氮质量、压强、灰层和岩石参数沿用 W1。没有混合气分压、湿度、降雨、溶解或稀薄气体扩散。
2. W2 从生成时按全深等温初始化，避免 W1 隔离深层随流入流出丢失能量；不接受 W1 快照直接续算。岩石显热 CᵣT，液相每 mol 以 cₗT 为参考，冰在熔点低一个熔化焓，蒸气在沸点高一个汽化焓，离开平台按各自定热容延伸。给定 H、n 反求温度和相分数。定压以焓吸收体积功，无第二次潜热源。未建模重力势能或机械流动。
3. Environment 复用 W1 子步与账本。每边按 D × 边长/中心距 × 液态 mol/m² 差转移，随量带走供方 cₗT，双端等量反号。D=10⁶ m²/s 是粗粒化平滑参数，不代表洋流、分子扩散或按地势排水。dt ≤ 0.25 A/(D Σ边长/中心距)，供方最多外流四分之一。冰反照率 0.55，凝聚相按 1 cm 等效厚度线性覆盖至全覆盖，均为代理假设。每步在临时列中求解并检查非负、温度与总量，失败不提交；外部只计吸收和外逸。moved_mol、carried_J 是内部绝对累计量。
4. checkpoint.cpp 复核版本、静态参数、库存、能量与终止符，重算派生量。未做恶意篡改防护。main.cpp 提供导出、恢复和选区查询。测试与对照在 tests/planet 下。

## 离线物性与反应依据

D 盘独立 venv D:\ObserverEnv\w2，CPython 3.12，未改系统 PATH。仅生成与复核数据时运行 tests/planet/reference.py。使用 pip install CoolProp==7.2.0 cantera==3.2.0 iapws==1.5.5 scipy==1.18.1 numpy==2.6.0。按安装元数据核验 [CoolProp](https://pypi.org/project/CoolProp/7.2.0/) MIT、[iapws](https://pypi.org/project/iapws/1.5.5/) GPL v3、[Cantera](https://pypi.org/project/cantera/3.2.0/) BSD-3-Clause。仅提交自写脚本和小量计算输出，不分发这些包、源码或机制文件，C++ 不链接它们。

|1 bar 纯质|限定 K|熔点 / 沸点 K|熔化 / 汽化 J/mol|固 / 液 / 气 J/(mol K)|
|---|---|---|---|---|
|水|260–390|273.152618 / 372.755929|6006.684 / 40668.454|37.7723 / 75.37687 / 37.44382|
|甲烷|95–125|不支持 / 111.507626|不支持 / 8199.784|不支持 / 54.6724 / 35.55817|

液相密度沿用 W0 两锚点。冰用 IAPWS 熔线和冰焓，液体取熔点上方 10⁻⁵ K；饱和焓差与热容取 CoolProp。表中温度与离线点差 <10⁻⁶ K、潜热舍入差 <0.001 J/mol。限域是模型采用区间，没有验证全区间定热容误差。

独立高温容器仅含中性 O、O₂，101325 Pa，2800–3500 K。2O ⇌ O₂ 的化学计量向量为 (−2,+1)，编译期检查氧与电荷。Cantera air.yaml 中两物种的标准焓（含形成焓）和 ln Kp 每 100 K 取点线性插值。按标准压理想气体摩尔分数关系与初始焓二分求平衡，超出可解区间拒绝。只做恒焓平衡夹具，无速率、无默认行星反应。两组初始 O/O₂ 为 0.1/0.9 mol，3100、3200 K；对照 Cantera 直接 HP 求解，最大温差 0.568 K 以内、原子氧摩尔分数差 <0.000087，焓差 <10⁻⁸ J。共用基础物性，独立的是求解路径。另测反向、空库存和负库存拒绝。

## 自评与实测

Windows Release 35/35，7.80 秒，W2 六项独立复跑通过。详细原始数据见日志。

|条款|证据与判断|
|---|---|
|零库存与物种边界|dry 零转移、无空气；错误压力、未知数据、越界甲烷拒绝。通过所测范围。|
|相变与回滚|2 mol 平台解析检查。N=1 低热容夹具，1 s 步长。默认显热交换下 500 s 未结冰，3000 s 夜侧仍为 276.55 K，保留为阴性对照。隔离显热交换后 366 s 观察到冰。恒星光度分别放大 3、100 倍的水、甲烷夹具在 76、20 s 观察到汽化。均为受控边界，不声称常规预设会沸腾。越界步拒绝并回滚。|
|跨面与守恒|N=8 关闭外部辐射，24×600 s，逐格核对首步与跨面需求，五元素误差 ≤10⁻¹² 相对量。水、甲烷总能变化绝对值相对初始地表焓 <4×10⁻¹⁷。|
|步长敏感性|湿润 N=8、14400 s，600/300/150 s 对 75 s 的液体物种总库存场相对 L1 差 2.3494×10⁻⁵、1.0058×10⁻⁵、3.3511×10⁻⁶。仅证明该场景步长细化趋势。|
|存档|干岩、水、甲烷续跑及相变平台恢复通过，截断、错误版本、尾随数据拒绝。N=64 四预设均完成 48×1800 s，每份相态表 24576 行。wet 24+24 步对连续 48 步，六文件哈希一致。|
|反应|两物种平衡通过上述误差门槛。不能外推为通用反应网络。|

待 ChatGPT 独立验收。未进入 W3。
