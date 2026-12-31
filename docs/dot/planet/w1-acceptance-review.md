# Observer W1 · dot 独立验收报告

2026-12-31（北京时间）。**结论：W1 在明确的固定相态、简化辐射/热扩散和短期验证范围内通过。无必须阻止 W2 的新增缺陷；建议交 ChatGPT 签收后由用户决定下一阶段。** 不代替 ChatGPT 或用户验收，不启动 W2，不修改源码。

## 1. 版本与审查依据

- [正式开发计划 §3 与 W3 接口预留约束](https://github.com/waiwaiwsi/Observer/blob/88bca0360a202886b7ebabe50b28ec03f29c671e/docs/chatgpt/planet-development-plan.md)、[P1 研究](p1-environment.md)、[P3 统一架构](p3-architecture.md)、[P5 综合方案](p5-integrated-plan.md)。
- 固定源码 [a4e6dc1713cddbd9f40de241b8b5cf3ccc3ae71b](https://github.com/waiwaiwsi/Observer/commit/a4e6dc1713cddbd9f40de241b8b5cf3ccc3ae71b)；提交验收报告的 [3178b14f5541e168372f346129b26827231b647d](https://github.com/waiwaiwsi/Observer/commit/3178b14f5541e168372f346129b26827231b647d) 仅新增报告与日志，不改变物理源码。
- [Codex 自验](https://github.com/waiwaiwsi/Observer/blob/3178b14f5541e168372f346129b26827231b647d/docs/codex/planet/w1-report.md) 和 [原始日志](https://github.com/waiwaiwsi/Observer/blob/3178b14f5541e168372f346129b26827231b647d/docs/codex/planet/w1-tests.txt)：Windows Release CTest 29/29，7.93 秒。此为 Codex 缓存的真实运行报告，不是 dot 在用户本机重跑；用户本人 W1 尚未复验。
- 对比 W0 报告提交 22ac6b35，W1 改动仅 src/planet、tests/planet、docs/codex/planet，M0/A/B 旧代码未变动。W0 用户 dry/wet 和三文件导出已通过，不把 W0 用户实测当成 W1 本机实测。

## 2. 独立编译、运行和回归

dot 在独立 Linux 云电脑克隆并检出上述固定源码，GCC 14.2.0，C++20，-O3 -DNDEBUG -Wall -Wextra -Wpedantic。云电脑未安装 CMake，因此直接用原 CMake 的目标源文件和测试参数编译、链接并逐个运行；不是独立 CMake 流程或 Windows 性能验收。

```bash
for f in mesh config world sun environment; do
  g++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Isrc/planet -c src/planet/$f.cpp -o $f.o
done
ar rcs libplanet.a mesh.o config.o world.o sun.o environment.o
g++ -std=c++20 -O3 -DNDEBUG -Isrc/planet tests/planet/environment.cpp libplanet.a -o environment_test
g++ -std=c++20 -O3 -DNDEBUG -Isrc/planet tests/planet/world.cpp libplanet.a -o planet_test
g++ -std=c++20 -O3 -DNDEBUG -Isrc/planet src/planet/main.cpp libplanet.a -o observer_planet
# 以相同选项编译旧 tests/m0.cpp、space.cpp、b_balance.cpp、b_contract.cpp，再按原 CMake 测试参数全部运行
```

**29/29 通过：W1 新增 8/8，W0 6/6、M0 7/7、M1-A 6/6、M1-B 2/2。** 旧 space.hpp:181 的 GCC maybe-uninitialized 警告与 W0 同样出现，相关源文件未变化且测试通过，不作为 W1 新缺陷或已经证实的未定义行为。

| 正式 W1 验收条款 | 结论 | 独立证据 |
|---|---|---|
| 日照随轨道、自转、季节变化 | 通过 | 昼夜、逆行、同步锁定、极昼/极夜、偏心开普勒正例及平方反比；N8/N16/N32/N64 投影面积误差递减，N64 最大相对误差 8.0066×10⁻⁵（0.00801%） |
| 单地表与可选灰层，能量账 | 通过 | N16 四种世界一天，账本残差最大相对值 2.33393×10⁻¹⁵，低于 10⁻¹⁰；真空黑体、灰层能量、无外部输入闭合、跨面热通量正反配对 |
| 不用温度裁剪隐藏错误 | 通过 | 能量 J 为权威，温度 E/C，超出 90–500 K 直接拒绝；极端配置完整请求回滚，刚性细分有上限；不把拒绝等同长期可运行 |
| 暂停、单步、加速、只读查询 | 通过（无头范围） | pause/tick/single 测试、不同查询频率和速度严格相同；实际图层、镜头和帧率联测待 W3 |
| 步长减半结果收敛 | 通过（固定对照） | N16 干岩/含水，1800/900/450 s 相对于 225 s 参考连续下降；见下表 |
| 旧模块和库存 | 通过 | 旧 21/21 回归；原有库存与地形不改，时钟推进；未另建水库 |

| N16 一天面积加权 RMS K（参考 225 s） | 1800 s | 900 s | 450 s |
|---|---:|---:|---:|
| 干岩地表 | 0.0025934480 | 0.0006671837 | 0.0001914754 |
| 湿润地表 | 0.0029685165 | 0.0012671727 | 0.0003997026 |
| 湿润气层 | 0.0035922608 | 0.0015248746 | 0.0005080856 |

跨面单边通量对离散式相对误差 N4 3.41903×10⁻⁶、N16 4.46239×10⁻⁸、N64 2.20566×10⁻⁹；没有因此声称连续热扩散空间收敛。

## 3. 与原测例独立的 CSV 数值复核

额外使用真正 CLI（相同固定源码）运行 dry/wet/ocean/methane 四例，均 N64、48×1800 s＝86400 s；分别导出初始与终点。独立 Python 逐行读每例 24,576 个区域的 geometry、mol、surface_J/air_J、温度和辐射。用二分法独立求开普勒方程（非 C++ 实现的带保护 Newton），从轨道和自转重新构造恒星向量，用点积检验实际入射；从 mol、摩尔质量、活跃液深计算 C，再由 E/C、σT⁴ 与灰层公式核算输出；由起终状态真实能量差与累计外部吸收/外逸计算残差。

| 场景 | 独立能量残差 / (吸收+外逸) | 最大入射误差 W/m² | 最大外逸误差 W/m² |
|---|---:|---:|---:|
| dry | 1.755×10⁻¹⁶ | 1.052×10⁻¹² | 1.705×10⁻¹³ |
| wet | 1.357×10⁻¹⁶ | 1.052×10⁻¹² | 1.705×10⁻¹³ |
| ocean | 5.306×10⁻¹⁶ | 1.052×10⁻¹² | 1.705×10⁻¹³ |
| methane | 6.926×10⁻¹⁵ | 2.487×10⁻¹⁴ | 2.665×10⁻¹⁵ |

四例初始与终点 regions.csv、edges.csv 分别字节相同（地形、库存不变）；干岩全区气温为空，其他有气层；热容独立复算相对差为 0，温度与 E/C 一致。含水场景以 speed=6、8 次调度代替 speed=1、48 次调度，改查询区域至 100，终态 environment.csv/regions.csv 字节相同。这是同一构建、声明范围内复核，不保证跨平台位级一致。

## 4. 科研边界和架构意见（不扩大 W1）

- 日照采用两体椭圆、近心对应分点的约定和带符号自转，无地形遮挡、无完整天体力学。足以作为当前模型。
- 灰层公式满足能量代数：地表净辐射/显热变化为 A−Bs+εBa−H，气层为 εBs−2εBa+H，合计 A−(1−ε)Bs−εBa。灰光学、反照率和热扩散系数是代理参数，**并不是经真实 N₂ 光谱或行星气候校准的数据**。气体目前只有均匀 N₂；地表显热只计最多 1 m 液层，深部暂隔离。水/甲烷热容沿用 1 bar 锚点（75.377/54.672 J mol⁻¹ K⁻¹），NIST 动态原表在 W0 独立访问受阻，本次没有再次独立取得原始物性表。上述计算复核不等同于真实气候预测。
- W1 只跟踪固定相态显热，无潜热、形成能、真实风场、降雨、物质输运/反应；90–500 K 安全适用包络不是每种液体的热力学稳定区。全零热库没有定义温度，显式拒绝 W1 演化而非补材料。现有短期温度变化与守恒实验不能外推长期地质、气候或任意冷/热世界。
- **W2 关键衔接：** W1 当前在 Environment 内使用 PlanetState 的 surfaceJ/airJ、固定 Column 热容/灰系数及独立累积 Ledger。W2 应在同一权威库存与能量事务中更新相态和热容/气柱/反照率等派生量，不因重新计算 C 或创建/消失气层而凭空增减能量；明确显热、参考能与潜热的关系，不复用初态全局均液函数做逐步水动力。这个是后续实现条件，不是要求现在编写 W2。
- **W3 接口预留通过当前范围审查：** 核心没有图形或网页依赖；稳定 RegionId、区域几何、mol、时钟、地形、能量列、温度与日照都有可查询来源；Environment::state()/read()/sun()/ledger() 为 const 读取。现阶段 const 引用不是并发不可变快照，CSV 也不是存档或稳定 API。W3 时再在一致提交点建立只读快照、适配桌面或网页 UI，真实帧率/镜头无干预与保存恢复需实测。符合 GPT 已更新的不提前搭建完整 UI API 的要求。

## 5. 建议放行

W1 通过 dot 独立验收。唯一关键的后续工作是让 W2 真正把相变、物质流动及可验证反应接入同一能量/库存体系，并用不同物种各自的物性及适用范围，不把 W1 的固定相态代理扩大成真实气象。W3 可视化与存档仍按原阶段正式实施。保持 W0/W1/M0/A/B 回归测试。待 GPT 独立签收及用户决定，不自行启动 W2。
