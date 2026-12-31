# Observer W0 · dot 独立验收报告

2026-12-31（北京时间）｜结论：**dot 同意 W0 在已声明的模型边界内通过，建议交 ChatGPT 完成阶段签收，由用户决定启动 W1。** 本报告不代替 ChatGPT 或用户的签收，不启动 W1，不修改代码。

## 1. 审查基准与版本

- 正式依据：[最终开发计划 §2](https://github.com/waiwaiwsi/Observer/blob/487387a0d17da9262549ec021bc175060df7ca36/docs/chatgpt/planet-development-plan.md)、[P0–P5 总验收](https://github.com/waiwaiwsi/Observer/blob/487387a0d17da9262549ec021bc175060df7ca36/docs/chatgpt/planet-p0-p5-final-acceptance.md)、[P5 综合方案](p5-integrated-plan.md)。
- 被验收源码：[`6ab6db18faf0571030d3807e2c76970004dd1a6a`](https://github.com/waiwaiwsi/Observer/commit/6ab6db18faf0571030d3807e2c76970004dd1a6a)；Codex 报告提交 [`22ac6b3503af86728afaa43342afff53aa0c395a`](https://github.com/waiwaiwsi/Observer/commit/22ac6b3503af86728afaa43342afff53aa0c395a) 仅新增三份文档，源码不变。
- [Codex 自评](https://github.com/waiwaiwsi/Observer/blob/22ac6b3503af86728afaa43342afff53aa0c395a/docs/codex/planet/w0-report.md) 与 [原始日志](https://github.com/waiwaiwsi/Observer/blob/22ac6b3503af86728afaa43342afff53aa0c395a/docs/codex/planet/w0-tests.txt)：Windows Clang 23.1.8、CMake 4.5.2、Ninja 1.13.2，干净环境 CTest 21/21、6.83 秒。此为 Codex 的 Windows 证据，不是 dot 或用户本人在本机重新执行的证据。
- W0 自开工基线 `8d128125` 至源码提交的差异只涉及新增 `src/planet/`、`tests/planet/`、`docs/codex/planet/` 和根 CMake 增加子目录；M0/M1-A/M1-B 旧文件未变动。本轮没有修改 README 或其他人员目录。

## 2. 独立运行与逐项验收

在 dot Linux 云电脑独立克隆仓库并 checkout 固定源码，GCC 14.2.0、C++20、-O3 -DNDEBUG -Wall -Wextra -Wpedantic。云环境未提供 CMake，直接按原 CMake 中相同目标、源文件和测试参数编译并执行，不宣称在 Linux 复现 CTest 构建流程。

```bash
g++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Isrc/planet src/planet/{mesh,config,world}.cpp tests/planet/world.cpp -o planet_test
g++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Isrc/planet src/planet/{mesh,config,world,main}.cpp -o observer_planet
# 用同样编译选项及 -Isrc 分别编译 tests/m0.cpp、tests/space.cpp、tests/b_balance.cpp、tests/b_contract.cpp
# 跑根 CMake 与子目录 CMake 登记的全部 21 个测试参数
```

**结果 21/21（W0 6/6、M0 7/7、M1-A 6/6、M1-B 2/2）。** GCC 对旧 `src/space.hpp:181` 的 optional pending 提示可能未初始化，属于基线未变动代码的编译警告，测试通过；不把它当成本轮新增缺陷或已证实 UB。未开展 W4 性能测试。

| 正式 W0 验收项 | 独立结果 | 结论 |
|---|---|---|
| 区域、接缝、边 ID 和几何 | N=1、2、7、32、64、128 测试通过；N64 24,576 区域、49,152 边、768 接缝边；所有分辨率面积最大相对误差 4.2891×10⁻¹⁶，低于 10⁻¹² 容差；另从 CSV 独立检查边端双向引用、ID 连续、正边长 | 通过 |
| 种子、锁定、修改 | 同输入全状态相同；改变种子改变地形；锁定轨道/水量/地形及高度尺度不变，解锁可重生成；固定 N64 含水世界的三份 CSV/TXT 导出在同一 Linux 构建重复运行时字节相同；已有目录拒绝覆盖 | 通过 |
| 天体相容检查 | 地球、火星、金星量级重力；逆行及圆轨道零倾角同步正例；相矛盾重力、周期、氮质量、近心碰撞、非法温压、错误版本、负库存/混合液拒绝。输入恒星是独立给定的边界参数，非完整恒星演化或长期轨道稳定性计算 | 通过，限报告支持范围 |
| 零水、零气、零液 | dry 三项精确零；另有全零可交换表层库存和仅气体初态；无液面为 none；ocean 覆盖 100%；methane 零水可有液体 | 通过 |
| 物质账 | mol 唯一分区域库存，元素计量推导；独立从 CLI CSV 计算质量与体积，最大相对质量误差 1.31×10⁻¹⁶，低于 10⁻¹¹；没有隐式补水/补气 | 通过 |
| 保护旧结果 | 独立运行旧 15/15 测试通过，文件 diff 未更改旧科研规则及阴性结论 | 通过 |

独立 CSV 验证：N64 每例均逐行读取 24,576 区域及 49,152 边，计算球面面积、每个边两侧引用、各物种 mol×摩尔质量、由区域面积和液深求体积/覆盖；四例面积误差均约 2.22×10⁻¹⁶（独立求和算法不同）。结果：

| 配置 | seed | 液覆盖面积比例 | 体积 m³ | 质量最大相对误差 |
|---|---:|---:|---:|---:|
| dry | 101 | 0 | 0 | 0 |
| wet | 202 | 0.318532250308 | 7.01255246892×10¹⁶ | 0 |
| ocean | 303 | 1 | 2.00358641969×10¹⁸ | 1.31×10⁻¹⁶ |
| methane | 404 | 0.367379824667 | 9.11286280585×10¹⁶ | 0 |

独立负例 CLI：近心距 1 m、重力 12 m/s² 与默认天体矛盾、液水配零气压（当前锚点外）、甲烷配 293.15 K、混合水/甲烷、直接编辑锁定轨道参数均显式拒绝。全零表层、仅气体、逆行与圆轨道同步均接受。

## 3. 科学边界与非阻塞事项

1. **仅初态，不是气候或真实地质。** 参考球面面积及重力、五层 3D 平滑值噪声、库存初始化满足 W0 简化合同。相同标高的各独立初始洼地可预置液体，并不意味着运行中全星球液体瞬时相通。不能将此生成器重复调用为演化过程。
2. N₂ 气层单独按薄层近似 (m=pA/g) 初始化；水/甲烷只支持 1 bar、293.15 K 或 100 K 的纯物质密度锚点，**不是完整相平衡，更非 Titan 复现**。Codex 提供 NIST SRD69 直接查询链接与数值（水 998.21、甲烷 438.94 kg/m³）；本轮独立读取 NIST 动态接口遇到 HTTP 403，未能重新下载原表，不将一致的数值账当作独立物性验证。当前仅是明确锚点的初始化候选；扩展 W2 前应复核原始物性和适用范围。水不作为必需物质，其他温压/混合液不伪造。
3. 物种表目前只有 SiO₂(s)、N₂(g)、H₂O(l)、CH₄(l)；表层物质不是整颗星球成分，固定行星内部不作为可消费库存。全部气液相/真实矿物学和宽温压不在当前 W0 范围。数据合同尚无运行期能量与事务；W1 必须建立能量权威状态而不重复库存。
4. 稳定 ID 与分辨率绑定；跨分辨率同一地理位置的身份继承、长时存档和历史查询尚不支持，不应将 CSV 导出视为可恢复模拟存档。跨平台浮点逐位相同也未承诺。
5. 本轮未发现影响 W0 交付的新增阻塞缺陷。上述边界按阶段落实即可，无需为未来问题提前阻塞。

## 4. 下一阶段仅建议

- 按正式 W1 实现统一区域能量与物理时钟，先干岩真空日照、昼夜、自转/轨道几何和热收支，再加入可选灰大气。
- 日照几何、能量残差、步长收敛以及观察不改物理是 W1 的关键门槛。保留三个独立场景与已有 21 项回归。
- 无物性支持或无库存时直接标记不适用/不支持，不强制生成水、气体、温度或气候。不要提前启动 W2–W4。

**当前进度：P0–P5 纸面调研已通过；W0 已实现且 dot 独立验收通过；W1–W4 尚未开始。按正式阶段流程待 ChatGPT 签收及用户决定。M1-B 阴性结论保持，不是宏观世界开发的前提。**
