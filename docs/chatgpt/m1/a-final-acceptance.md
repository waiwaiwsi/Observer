# M1-A 三方最终验收报告

日期：2026-12-31（北京时间）

## 1. 固定验收依据

- [源码 0728396033fd0b8810f2640ffa34aa2c88112220](https://github.com/waiwaiwsi/Observer/commit/0728396033fd0b8810f2640ffa34aa2c88112220)
- [Codex 验收申请](https://github.com/waiwaiwsi/Observer/blob/632a7010518e24167654fe55cff6748e7c42c15e/docs/codex/m1/a-report.md)及[原始回归日志](https://github.com/waiwaiwsi/Observer/blob/632a7010518e24167654fe55cff6748e7c42c15e/docs/codex/m1/a-evidence/static-regression.txt)
- [dot 独立最终验收 §10](https://github.com/waiwaiwsi/Observer/blob/dcf46ce4897196bbe3b6def4dc8f09124047b348/docs/dot/m1/a-acceptance-review.md)
- [现行通用资源管理规范](https://github.com/waiwaiwsi/Observer/blob/d765fbc1c506abbe67cf92ea6253894a0c1c2e03/docs/chatgpt/resource-management.md)

## 2. 验收结果

| 项目 | 结论 |
|---|---|
| 独立材料 ID、X/Y 类型、活化态 | 固定拓扑范围通过 |
| 端口与几何边互校、初始内能 | 通过 |
| 64 粒子 32X/32Y、模板材料扣除 | 通过 |
| 重复 ID、错误端口/能量、占用出端活化拒绝 | 通过 |
| 内存快照、观察截点及逐事件回放 | 通过 |
| Codex Windows 构建及回归 | 13/13，M0 7/7，A 6/6，测试墙时 2.46 秒 |
| dot Linux GCC 独立编译及回归 | 13/13 |
| ChatGPT 最新源码、测试日志及证据审查 | 通过 |

ChatGPT 已检查修复后的 src/space.hpp、tests/space.cpp、构建与测试日志及 dot 独立复验意见。Clock 私有持有 Inventory，材料身份与几何槽位分离，显式端口以材料 ID 记录。未发现本阶段必须追加的修复。原空间运动规则、种子及统计样本未改变。ChatGPT 此次未独立编译执行 C++。

## 3. 冻结回归证据

修复前后均为 1,104 个双体状态、12,224 条成功有向边、515 次受阻事件，四粒链 D_COM(16τ)=0.06565093994140625（报告显示 0.0656509）。Codex 与 dot 的复验均确认两份冻结 CSV 一致（跨平台换行规范化后逐字节一致）。

- motion.csv SHA-256：37eb783c0df5db001b5aadd5c9436d63259a73ec65cd9c7ceacddbe0c37d2052
- chain.csv SHA-256：eafc110bf7b2b38576b66668bdbfbc9be948c65962d9f3337258114b66404a23

ChatGPT 此前已独立复算冻结原始 CSV 的统计量；本轮核对回归日志与独立复验报告，不将相同种子重演计为新增独立随机样本。自由无记忆单体 QV 判据通过；1τ、4τ 的端点方向区间超界仍保留，后续 D 独立检验不得省略。磁盘重启、动态化学、跨世界身份管理未验证。

## 4. 用户实机复现状态

**本阶段没有用户本人实机复现。** Codex 在用户设备上完成的 Windows 自动化构建与测试不等于用户本人独立操作复验；dot 云端独立复验亦不等于用户实机复现。不得将本报告写作用户已亲自运行、确认测试或完成实机验收。用户要求明确记录这一缺口。本次三方技术验收依据为上述 Codex、dot 与 ChatGPT 证据，不以用户本人复现作为已完成事项。

## 5. 资源与代码边界

按用户批准的通用资源管理规范，旧阶段资源硬限不再构成放行条件。历史 CPU/RAM 计量未知仍保留，不追认历史合规，不要求恢复不可追溯记录。当前测试性能数据仅作参考。禁止无意义资源浪费及低质量代码，不降低科研标准。现有固定拓扑实现不代表未来大规模性能已验证。

## 6. 最终签收与下一阶段

Codex 自测通过；dot 对同一固定源码正式签收；ChatGPT 技术审查正式签收。**M1-A 三方验收通过，放行 M1-B RC2 原参数负对照实验。**

仅允许按已审查 RC2 实施原参数负对照，保留固定样本、科学阈值、物料及能量账本和停止条件。原参数不得晋升正式候选；不得为达成复制而保护模板或擅自修改物性。缺乏独立物理依据的新候选不得实施；负结果是合法结论。B 尚无实测化学或复制结果，不自动放行 C/D/E 或 M2。此次签收不声称证明生命起源。

本报告仅新增 ChatGPT 自有验收文件，不修改其他方报告、源码或历史证据，不代表已启动 Codex。
