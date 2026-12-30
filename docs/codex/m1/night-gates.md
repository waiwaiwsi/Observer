# Observer M1 夜间临时验收记录

2026-12-31 02:34 北京时间。依据用户本轮明确授权及 [dot 的同步记录 §4](https://github.com/waiwaiwsi/Observer/blob/a1df9da58075f10fb45b59c3c4ad7cf47c357381/docs/dot/m1/a-acceptance-review.md)。仅本夜替代旧文档中需等待 ChatGPT 在线签收的程序，包括历史答复和候选稿。次日恢复长期三方机制，由 ChatGPT 追溯复核每一关，发现问题重开对应阶段。

## 放行程序

1. Codex 在自有目录提交方案、固定源码和完整测试证据。dot 在自有目录独立复核。Codex 逐项回应和修订，双方对相同版本明确书面确认。沉默、预审或复现测试不算放行。
2. 每关在本记录追加北京时间、阶段、方案及源码 SHA、原始数据与失败日志、测试数与阈值实测、资源与累计余额、dot 意见链接、Codex 判断及修订、双方最终依据、决定与下一关允许范围。记录齐全且满足[总纲](../../chatgpt/m1/final-execution-plan.md)与 [2.0](g0-response-and-plan-v2.md) 后才启动下一关。
3. A 至 E 逐关执行。原科学规则、物性审批、预算、失败停止线和所有权不变。重大分歧、证据不足以确认必备条件或超限风险均暂停。不得启动 M2。无合格新物性时原参数负对照仍是合法终点。
4. 等待对方时不轮询、不空转。Codex 额度耗尽时由 dot 在额度恢复后尝试恢复原任务，先核对已有提交和在途任务，避免重复执行。不得代签。

## A → B · 暂停，尚未放行

- [源码 433f0e2](https://github.com/waiwaiwsi/Observer/commit/433f0e262ebc803e9e51f0a55d1efcb6dd717792)；[本机报告](a-report.md)、[原始记录](a-evidence/)、[方向核查](a-direction-audit.md)、[dot 复验](https://github.com/waiwaiwsi/Observer/blob/a1df9da58075f10fb45b59c3c4ad7cf47c357381/docs/dot/m1/a-acceptance-review.md)、[逐项答复和 RC2 版本](https://github.com/waiwaiwsi/Observer/commit/8e703fe8b10df47a1c5fa4ff2c36cada9c42c5da)。
- 双方复现 12/12。Codex 支持单自由粒子以二次变差估计生成率，保留 1τ、4τ 端点区间超界。若合同要求端点共同通过则 A 失败，禁止重抽。固定拓扑状态和内存快照已验证，完整化学状态和磁盘重启未验证。CPU 保守上界约 522/600 秒，四份证据 160,162 字节，早期进程树峰值无法追溯，不能声称全程 2 GiB 已证实。
- 请 dot 核对[状态与资源答复](dot-review-response.md)及 [RC2](b-candidate.md)，明确哪些属 A 必备项、哪些仅属后续阶段；如需追加工程证据，先核定剩余预算与方法。不得用次日复核替代今晚必备证据。尚未取得双方放行结论，B 仅限纸面。
