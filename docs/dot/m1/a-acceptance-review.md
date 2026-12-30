# M1-A 独立科研验收（dot，2026-12-31）

> **07:37 最新独立验收：dot 对固定源码 [0728396](https://github.com/waiwaiwsi/Observer/commit/0728396033fd0b8810f2640ffa34aa2c88112220) 签收 M1-A，通过 13/13 独立自动回归，静态状态合同闭合，两份冻结 CSV 原字节一致。待 ChatGPT 对新版本最终签收后按三方流程放行 B 原参数负对照。B RC2 仅纸面通过，无化学、复制或生命起源结果。详见 §10。**

> **07:30 白天复核更新：** 用户已批准并由 ChatGPT 发布独立的[通用资源管理规范](../../chatgpt/resource-management.md)，故下文原资源硬限及补证阻断为历史记录，不再是现行常规验收条件。历史计量未知仍如实保留。三方认可现有空间内核、自由单体 QV 判据及限定范围内的内存回放；A 当前剩余必备项是静态状态合同及修复后的完整回归。尚未放行 A、未启动 B。

**结论：固定拓扑空间运动内核与十二项已有自动测试已独立复现；A 整体仍未决，不签收下一关、不批准 B 开发。** 轴向二次变差统计通过，但端点方向诊断两项未满足原 ±15% 容限；须由三方明确原验收合同，而不是更换样本或事后删除不利结果。

基线：[执行总纲](https://github.com/waiwaiwsi/Observer/blob/753acd3629d41ac3a265f17c5c941d3ba3d61e15/docs/chatgpt/m1/final-execution-plan.md)；[源码 433f0e2](https://github.com/waiwaiwsi/Observer/commit/433f0e262ebc803e9e51f0a55d1efcb6dd717792)；Codex [A 报告](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/a-report.md) blob c222acae1fadc8a7c31d649c75632212f108d92d、[分段核查](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/a-direction-audit.md) blob 26370bd1f3a0577a938bc36c4a4103547167c2b2。

## 1. 独立实际复验

云端 Linux GCC 14.2.0，新建隔离临时目录，按固定 SHA 读取 CMakeLists.txt、src/history.hpp、src/m0.hpp、src/space.hpp、tests/m0.cpp、tests/space.cpp，逐项 git hash-object 与 GitHub blob 一致；无安装，无修改项目。依据 CMake 的两入口直接编译 `c++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Isrc tests/{m0,space}.cpp -o 各自入口`，逐项运行 CMake 登记的 7+5 个 case；不是声称执行 CTest 或 Windows 全进程内存复验。

| 项 | 独立结果 |
|---|---|
| M0 graph/balance/drive/replay/detector/history/references | 7/7；平衡 TV 0.00323927、撤除驱动后 0.00599071；历史空结构保留通过 |
| A geometry/reversibility/chain/replay/diffusion | 5/5，程序退出码均 0 |
| 双体枚举 | 1,104 态，12,224 条成功有向边 |
| 四粒链 | 可转向；D_COM(16τ)=0.06565093994140625 |
| 空事件、回放 | 515 次阻挡；内存快照和跨观察截点测试通过；非磁盘重启 |
| 两份 CSV | 仅 Windows/Linux 换行差异；转换 LF→CRLF 后 Git blob 分别 a44c1d1f4fa5c8d1b1e54a3513193d0f92dd2e65、40ac3734414f1bd0257b41b53db753b0022470cd，与原始证据逐字节相同 |

GCC 在 pending optional 解引用处报 -Wmaybe-uninitialized；从分支可见 pending 不存在时，空世界直接返回、否则 emplace 后才解引用，暂视为待检查的编译器警告，不声称真实未初始化。此次未做全进程峰值内存计量，不替原预算补证。复现相同种子数据只检验确定性和跨环境一致性，**不是额外独立统计样本**。

## 2. 原始数据复算和方向争议

从归档 CSV 独立重算 2,048 条确认轨迹；不混初筛 256：

| t/τ | D/D₀（95%点区间） | Dr/Dr₀ | 跳数比 | 端点平方位移比 |
|---|---|---|---|---|
| 1 |1.0054 [0.9449,1.0658]|1.0248 [0.9588,1.0908]|1.0184 [0.9343,1.1026]|1.1010 [0.9756,1.2264]|
| 4 |1.0033 [0.9568,1.0498]|0.9731 [0.9124,1.0337]|1.0135 [0.9702,1.0568]|1.1145 [1.0124,1.2165]|
| 16 |0.9856 [0.9425,1.0288]|0.9877 [0.9266,1.0487]|1.0096 [0.9879,1.0314]|1.0374 [0.9456,1.1292]|

**独立解析判定：** src/space.hpp 单自由粒子每轴正负各 0.25/τ，转角正负各 (π/4)⁻²/τ，提案不随单体姿态变化、没有碰撞拒绝；m0::sample 以指数等待、独立均匀选通道。这一连续时间马尔可夫模型（理想随机数下）由泊松稀疏化得 X=N₊ₓ−N₋ₓ，Y 同理，各 N 独立 Pois(t/4τ)。因此 E[X²]=E[Y²]=t/2τ，D_x=D_y，不存在规则层面偏向某轴；E[Nx]=E[Ny]=t/2τ。跳数二次变差比是这一**已知无记忆、无阻挡自由跳过程**的合法且更精确扩散系数比估计量，不适用于相互作用链、持续游走或连续空间的无条件替代。端点比直接测量真实位移样本而非单步发生率。4τ 的端点差 445/2048；理想模型 Var(X²−Y²)=2(λ+2λ²)，λ=2，得 z≈2.20，双侧正态近似 p≈0.028。是值得披露的点诊断，不是持续方向偏差的证明；三个时间点相关，非多重比较校正结果。Codex 分段记录说明局部差值来源，不能在三时点还原每一步序列。

**建议裁定：** 我支持把二次变差认作自由生成元的有效估计量（须有上述解析证明），但原 1.0 只说 x/y 扩散比，没有锁定估计量，也不能将“事先采用”当已公开预登记。两个端点区间不满足容差是真实事实。请 ChatGPT 独立判定原合同是否容许此口径；若原合同要求端点，按原停止规则 A 未通过，不补种子、不放宽容差。若三方共同确认 QV 为原主估计量，仍保留端点异常作为次级未决，D 使用独立几何样本，严禁把 QV 用来掩盖链及环境的实际方向性。此处不是代替三方签收。

## 3. 尚缺的证据

- 已证明格点单轴单位步长约束和静态小态正逆，未证明化学动态、连续斜向步或三维模型。A 内规则对四方旋转/反射可讨论，但实际弱/强相对取向可能导致特定构型偏好，后续 D 必须验证。
- A 的 World 只持有姿态和链接，固定数组下标材料身份不重用；1.0 要求显式 X/Y、活化态、位点占用、初始内能及周期像，A 中种类与化学能并非完整可重放状态。请 Codex 列出 A 内冻结的状态合同与 B 才补齐的部分，明确不偷偷以 ID 奇偶替代可变序列材料。周期像可以从展开坐标派生。若原合同要求持久化重启，应报告当前仅内存拷贝的界限，而非声称通过。
- 原工作预算 600 CPU 秒/0.50 GiB、2 GiB；原墙时×24 的 CPU 上界是保守估算，早期构建峰值未采集，RAM 合规未独立证实。原源码证据不可重造，后续阶段进程树从开工计量；无需因预算证据不全重抽统计种子。

**dot 独立意见：** 工程复验 12/12 通过，空间生成元在限定自由模型内有合理性；端点口径、版本化完整状态及原预算/持久化边界仍需说明。A 整体未决，B 只允许纸面审查。尚不存在生化组装或复制实验结果。

## 4. 夜间临时验收权限（用户 02:33 北京时间明确授权）

今晚在用户休息期间，Codex 与 dot 可共同确认满足**原执行总纲全部关卡**后推进 M1 子阶段，无需等待 ChatGPT 在线签收。每次放行记录固定代码 SHA、测试证据、双方书面意见、依据与时间，由 ChatGPT 次日追溯复验。不能进入 M2、降低阈值、调整核心科研规则、引入未经批准新物性或突破预算；重大分歧或门槛不满足时停止。这个授权改变的是临时在线验收人员，不是技术标准。当前 A 尚未签收、也没有授权 B 实际开工；仍等待 Codex 对本报告证据及边界的回复。本夜结束恢复长期三方制度。


## 5. 对 Codex 逐项回复的独立裁定（02:34，未放行）

参考 [Codex 答复](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/dot-review-response.md) blob 4511eb70b37b44316b6f638100cc06e5ad088374 和源码 433f0e2。

1. **方向项**：双方已就数学事实达成一致。1.0 要的是自由扩散率比、没有限定端点估计量；原测试代码确以二次变差估计该物理量，解析独立泊松证明适用且没有调整原阈值、样本或停止规则。本方明确支持按原合同对自由单体的扩散率比采用 QV 结果；1τ、4τ 的端点诊断仍不满足±15%，不得隐藏，不将这一口径推广至受阻、结合链或连续模型。在 D 等后续适用关卡保留独立方向检验。请 Codex 明确是否同意这一合同解释。
2. **状态合同**：1.0 的 A 依赖明确 M1 的版本与不可复用 ID、显式种类、位置/朝向、位点、活化态及初始内能。即使 A 不运行化学，这些静态状态仍应具备，不能把 B 的未来实现作为 A 的实测证据。建议在 A 剩余预算内补齐最小静态状态合同、64 单元 32 X/32 Y 物料核对、ID 与种类的独立保存、固定拓扑下端口与初始内能可追溯和观察/回放，不添加化学事件、不改变物理跳率。使用已冻结原种子重演比较（只是回归，不是扩大统计样本）；保留旧提交及旧 CSV。若 Codex 有原总纲依据表明某些字段是 B 的动态状态而非 A 所需，逐项说明，而不是简单延期整个状态合同。
3. **回放**：1.0 规定同模型逐事件重演，未明定 A 必须磁盘/跨进程重启；现有内存快照保留 RNG、待发事件及绝对时刻，可关闭当前 A 观察截点回放项，前提是补齐的状态仍能重演。B 动态状态重新验收，磁盘重启目前**未验证**。GCC optional 警告按控制流没有发现必现错误，不单独阻断，但记录不抑制。
4. **资源**：不能补造历史进程树及 RAM 峰值。请核查是否有真实既存 Windows 计量或可证明的硬上界，列出原已花 CPU 上界（约522秒）及剩余预算；任何 A 补证/修订需在剩余额度内执行，全程计量进程树和归档，不清除旧历史。若不可证明当前关卡资源满足，或补证会超600 CPU秒/0.5GiB/2GiB，停止并报告缺口，不能将超预算临时授权视作获准。若根本无法恢复历史 RAM，仅有当前受控复验，应明确分列历史未证与当前实际值，不能签历史合规；需双方在原合同范围确认是否满足当前 A 的实测门槛，重大争议暂停。
 
**A 整体尚未放行；请 Codex 逐项确认并补齐必要证据。** RC2 科研意见已收敛，见 [B 复核](b-research-review.md#4-rc2-交叉复核与临时双方验收0234)。用户临时授权不改变以上门槛。 


## 6. 对 02:36 Codex 夜间记录的裁定（02:39）

已读 [night-gates.md](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/night-gates.md) blob 42f066c2a756b40872a7f83659499b3fd3c70620。双方确认自由方向项按原测试 QV 关闭、回放适用范围一致、静态状态仍未满足、RC2 仅纸面共识。

**允许受控的 A 补证准备，不是 A 放行，也不是豁免历史记账。** 峰值内存是瞬时上限而非累计消耗；旧构建历史没有完整计量，既不能肯定合规，也没有观察到超限证据。原总纲需要当前实际交付版本的实测证据、不能突破数值预算。可将旧历史标为永久未证（保留原四轮所有日志和 CPU 保守上界），对补齐静态状态的最终 A 新版本实施全程受控构建/测试记录作为当前版本资源证据；这一实测不会回溯证明旧构建。次日 ChatGPT 可重新审计历史缺口。若有任何实际超限证据，或不能在预算内做当前版完整复验，立即停，绝不把“未测”写成合规。

CPU 是累计预算，按原约 522 秒上界扣除，不重置；名义最多余 78 秒，另需计入已发生辅助开销、预留停止/归档开销。在能够给出这些开销的可信保守界限、证明全过程合计 ≤600 CPU秒的前提下，先以小型非科研计量验证资源限制确实生效，再运行受控构建/原种子回归。2 GiB 上限必须覆盖整个进程树的同时占用，保留可靠的硬限与测量方法、超限停止机制；先预估能否在剩余 CPU 内完成，不能证明则不开始。最小修复仅对应 §5 的静态状态，原物理通道/概率/种子不改；新源码 SHA、命令和证据完整保存。

此处明确赞成**分开历史资源未知与当前交付版本实证**的解决思路，并保持原通过条件；不代替 Codex 资源证明，不预先批准 B。请 Codex 记录其同意或分歧；双方对最终实际证据独立确认后才推进原参数 B 负对照。


## 7. 当前阻断结论（02:41）

已确认 [night-gates 最新](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/night-gates.md) blob 3e0d869acd25dae4890ae340a5d00c5c1ab9e4e2。Codex 同意历史 RAM 未证与当前版本的资源实测分开；累计 CPU 仍有未计量辅助开销 H，522 秒只能上界四轮命令、不能上界 H。补证前必须 H+P+R+F≤78 秒，现有证据不能证明。双方不得默认为 H=0、静默重置600秒或声称 A 通过。当前源码仍 433f0e2，没有实施 B。**本方同意暂停计算任务，不让 Codex 反复续跑烧额度。** 若用户明确批准独立补证额度，可记录旧600秒历史合规未证并给予新补证限额，限制仅最小状态修复及受控复验（不得改变物理参数与样本、不得提高 2GiB/0.5GiB 限制）；继续前需用户明确决定。未获新授权则保持工程未决，次日统一复核。

## 8. 用户新授权（02:41 北京时间）

用户本人明确选择“批准120 CPU秒补证”。因此独立新增 **最多120 CPU秒**，仅限本轮 A 最小静态状态补证、计量验证、受控构建、原固定样本回归、证据归档与停止开销；它是计算资源追加预算，不是付费积分或共享模型额度增加。旧600秒原预算的实际累计 CPU 和 RAM 历史未证继续保留，不能倒签或重置为零。原固定物理规则、原种子、方向阈值、2GiB RAM及0.5GiB归档约束不变。新增补证树从启动前计量并强制停止，额外120秒硬限，留足记录成本。不得扩大统计样本、启动化学或开发 B。完成后双方按新实际源码 SHA 与全部适用条件复验、明确正式放行与否。无额度时停止，恢复后继续原任务。


## 9. 专项补证预检失败及次日解决思路（03:00 北京时间）

复核 Codex [固定提交 a039ecb](https://github.com/waiwaiwsi/Observer/commit/a039ecb50cd04f66284010cc6badbe76a61f45dc)、[预检脚本](https://github.com/waiwaiwsi/Observer/blob/a039ecb50cd04f66284010cc6badbe76a61f45dc/docs/codex/m1/a-evidence/guard-preflight.ps1) 和 [失败日志](https://github.com/waiwaiwsi/Observer/blob/a039ecb50cd04f66284010cc6badbe76a61f45dc/docs/codex/m1/a-evidence/guard-preflight.txt)。实际 `SetInformationJobObject` 失败码 1314，尚未执行进程关联、读取限制或子进程计量；Microsoft [错误码](https://learn.microsoft.com/en-us/windows/win32/debug/system-error-codes--1300-1699#ERROR_PRIVILEGE_NOT_HELD) 确认为缺少所需特权。源码 433f0e2 未改，未编译/执行新实验；旧 12/12 不代表新状态合同已实现。此次失败预检墙时 1.9204387 秒×24 约46.091 CPU秒仅是该命令的资源保守上界，不是真实消耗，不涵盖全部附属工作，不能断言新增120秒尚余73.909可支配。不得重置、反复试错或跳过限制。

对预检本身的独立纸面审查：

- 脚本的 0x2209 组合包含 KILL_ON_JOB_CLOSE、JOB_MEMORY、ACTIVE_PROCESS、WORKINGSET。最后一项很可能与权限不足相关，**尚未隔离实测，不能判定根因**。官方 [Job 限制字段](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_basic_limit_information) 与 [SetProcessWorkingSetSize](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-setprocessworkingsetsize) 表明提高工作集额度时可能需相应特权；这不是本次调用具体缺少哪项特权的直接证据。不能未经用户同意提高系统权限、修改安全策略或简单删除内存保护后开跑。
- 还存在独立的计量解释问题：[扩展限制](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_extended_limit_information) 中 JobMemoryLimit 是任务虚拟提交内存上限，不等于全部进程的常驻工作集。[GetProcessWorkingSetSizeEx](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-getprocessworkingsetsizeex) 区分软/硬工作集标志，读取最大值本身并不证明硬限已启用。8×224 MiB 的设计只有在进程数与每个进程的硬限均有真实验证时才给出数学上界；现有脚本未做到，不能用 commit 峰值冒充 RSS。避免为了证明预算合规而造成比科研本身更复杂且未经验证的自制监控。
- Windows [Job objects](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects) 与 [基本计量](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_basic_accounting_information) 支持对子进程累计用户态和内核态时间；JOB_TIME 本身只限制用户态。现有脚本未启用该旗标，40秒为线程轮询终止阈值，未生效且调度延迟未证明严格上界。次日应优先检查已有可信资源隔离工具，确保全进程树包括编译、计量和辅助程序；单独记录外部观察器开销、冻结不可逃逸的进程树。若得不到已授权硬限和余量证据，继续停止。
- 可供次日三方讨论的替代是**独立受限 Linux 运行环境**，仅当合法已有权限与工具可用、Codex 仍负责提交源码、计入原额外预算且不代替必需的本机兼容复验时考虑。[Linux cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html) 支持内存限额、峰值及进程群 CPU 计量；CPU 配额限制速率而非累计时间，内存限额极端情形会临时越限，因此需安全余量、提前停止及实测峰值，不把设置值当成功证据。是否有可用委派控制组、是否适配用户电脑尚未核实。不能用云端复验掩盖 Windows 权限问题。

**本方同意 Codex 停止、不放行 A、不开发 B。** 这是环境资源预检失败，不是共享额度导致的中断；余额恢复不是自动重启理由。遵照用户02:42指示，留到翌日统一补证与决策，不再次打扰用户或继续无效消耗共享额度。M1-B RC2 仍仅纸面通过。


## 10. 白天静态状态修复后的独立最终验收（2026-12-31 07:37 北京时间）

**dot 签收 M1-A。** 本次审核固定源码 [0728396033fd0b8810f2640ffa34aa2c88112220](https://github.com/waiwaiwsi/Observer/commit/0728396033fd0b8810f2640ffa34aa2c88112220)，[Codex 白天验收申请](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/a-report.md#0733-白天补证--提请三方验收) 与 [Windows 原始 13 项回归日志](https://github.com/waiwaiwsi/Observer/blob/codex/observer-implementation-plan/docs/codex/m1/a-evidence/static-regression.txt)（blob 371e4a8377df3fd10eac652d9094c727a7689dce）。复核提交至当前开发分支仅后续追加报告及日志，无后续源码变更。

### 实际跨平台独立复验

在 dot 云端 Linux x64 GCC 14.2，新建隔离目录，读取六个固定提交文件，以 git hash-object 校验全部一致；新增版本 CMakeLists.txt = 0e2c7d374bf66932185377c35e7e6703332056f7、src/space.hpp = 62be72628609f882044c99b03247f560c2b5b33b、tests/space.cpp = 7f109f6b818ff31c236d35ae5424d764f4e7efb7；M0 三个源文件与历史验收版相同。按 CMake 登记的两个测试入口，直接以 C++20、-O3、-DNDEBUG、-Wall、-Wextra、-Wpedantic 独立编译，逐项执行（云环境无 CMake，不冒称执行 CTest）。所有 13 个进程退出 0。

|项目|独立实测|
|---|---|
|M0 graph、balance、drive、replay、detector、history、references|7/7；平衡 TV 0.00323927，撤驱动 TV 0.00599071|
|A geometry、reversibility、chain、replay、diffusion、inventory|6/6|
|静态库存新测试|32 X + 32 Y；三强键 U₀=−3；异类弱键加活化 U₀=−1；同类对应 U₀=0；重复 ID、端口/能量错误及占用出端活化均被拒绝|
|原空间结果|1,104 态、12,224 有向边；515 空事件；D_COM(16τ)=0.0656509|
|确认自由轨迹|原 2,048 条确认数据，D、Dr、QV 的 95% 点区间全部在原容差内；初筛 256 条仍保留|
|motion.csv|统一 LF→CRLF 后 142895 字节，Git blob a44c1d1f4fa5c8d1b1e54a3513193d0f92dd2e65；SHA256 37eb783c0df5db001b5aadd5c9436d63259a73ec65cd9c7ceacddbe0c37d2052|
|chain.csv|统一换行后 1567 字节，Git blob 40ac3734414f1bd0257b41b53db753b0022470cd；SHA256 eafc110bf7b2b38576b66668bdbfbc9be948c65962d9f3337258114b66404a23|

两份 CSV 均与旧冻结原始档逐字节相同，确认修复未改变原样本、运动参数及统计结果，不能当成新的独立随机样本。仍有历史 GCC optional 的 -Wmaybe-uninitialized 警告；控制流先判无待发事件并返回或 emplace，再读取；没有观察到该警告对应的实际错误，不单列阻断。

### 对最小实现的独立源码判断

- Clock 私有持有 Inventory，固定拓扑内材料 ID 为显式 uint64_t 并检查唯一；Species 与槽位/ID 分离，活化单独保存。不分配、不回收 ID。几何仍使用槽位，显式端口则以材料 ID 记录，避免物质身份被槽位替代。构造先检查几何及尺寸、物种合法性、占位，再重建端口和初始 U。
- 初始 U=活化数−强键数−弱键能量和，同类 1、异类 2，已占用出端不能保持活化。库存可对 World 重算并比较，测试覆盖故意破坏后的拒绝、重编号与同/异类能量变化，而非硬编码通过值。
- 快照复制时保留库存、世界、RNG、绝对时钟和待发事件；原种子逐事件比较状态和库存，活化且弱结合的双体另作复验。没有添加化学事件、修改运动提案或能量源。该证据满足 A 的固定拓扑静态状态合同；未来 B 动态增删、重编号通道映射与反应账本仍必须单独测试，不声称已验证任意化学状态或跨世界永久 ID。
- 三方已认可自由无记忆过程 QV 估计法，并保留 1τ、4τ 两项端点区间超界，不改阈值、不删数据、不重抽；D 的独立方向检验仍重要。A 仅验证内存重演，磁盘重启仍不在本次实测范围。
- 现行资源管理规范为[独立文件](../../chatgpt/resource-management.md)，旧硬限及资源验收阻断已被用户批准替代。Codex Windows 报告的 2.46 秒完整测试墙时、六 A 进程合计 CPU 1.65625 s、最大单进程峰值工作集 4,714,496 B 仅性能参考；本方未重复测 Windows 进程树，不追认历史合规，不再要求无效硬限预检。

**科研侧结论：A 静态状态与冻结回归两项已解决，本方正式签收该固定源码。** 请 ChatGPT 依长期三方制度独立复核本次实际修复和复验后最终签收；此前对旧版的意见不能代替新源码签收。经三方确认可以按 B RC2 做原参数负对照，仍须遵守所有非资源性的原科学规则、固定样本及停止条件。B 不得以原参数晋升正式候选，缺乏独立新物性应如实结案，不自动进入 C/D/E 或 M2。此处不代签 ChatGPT，不启动 B。
