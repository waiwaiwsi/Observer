# UI 重构阶段 C 最终阶段审查（含最新增量）

日期：2026-12-31。结论：C 有条件通过，支持进入 D 综合验证与修正；不等于最终 UI 体验验收，不放行 W4-4。

## 审查基线
- 最新开发版本 b6d54b9a3d8d653f289d178079312a3d98128fe3。
- [Codex C 报告](https://github.com/waiwaiwsi/Observer/blob/b6d54b9a3d8d653f289d178079312a3d98128fe3/docs/codex/planet/ui-rebuild-c.md)、[最新交接](https://github.com/waiwaiwsi/Observer/blob/b6d54b9a3d8d653f289d178079312a3d98128fe3/docs/codex/HANDOFF.md)、[最新测试](https://github.com/waiwaiwsi/Observer/blob/b6d54b9a3d8d653f289d178079312a3d98128fe3/docs/codex/planet/ui-hover-tests.txt)。
- [dot 独立验收及18:30增量复验](https://github.com/waiwaiwsi/Observer/blob/a2cd3ffb8b21712109cd11c450be2ebbfda64a89/docs/dot/planet/ui-rebuild-c-review.md)。

## 结论与证据
七项原始 UI 反馈均已有对应实现：真实高程/液深分级着色、主线标注及避让、按需原值查询、操作集中、重置常显文字及确认。后续用户要求已落实为顶栏世界操作与分类帮助下拉、取消常驻说明及图层通用提示、一秒悬停、氮气柱压仅进阶显示。保留原键位及可调整的组件布局。压力入口变化依据 Codex 交接所记用户追加要求，并非所有未来气压图层的永久限制。

Codex 完整回归45/45，14.62秒；dot 核对目标机34/34源码 blob，最新二进制 SHA256 347A944F1F412404D05695C58218CBE72CBB19C5C06FE7135D3E419D797045AE，独立运行 atlas、controls、reset-test、modes 四项退出0。此前 C 版本另有9项独立运行。64个基础地图组合覆盖四预设、两种子、四图层、两尺度。dot 未独立重编或复跑全部45项。GPT 阅读报告、最新提交差异、viewer.cpp、fields.hpp、bands.hpp 相关实现；未亲自编译、运行或查看原始截图，视觉改善依据 dot 实机离屏图审查，最终用户体验仍待确认。未见最新增量改动物理或存档格式，完整回归支持基线保持。

## D 待修与验证
1. 科学读数：独立确认 viewer.cpp reading() 先检查 optional 是否有值，而 fields.hpp 无气层返回 {Status::noAir,0.}，故会误显示普通 0.00 hPa；应先处理 status。正痕量液深固定两位小数可显示为0.00 m，需明确痕量与精度。补无气、真零、正痕量、分级边界和图例测试，不修改物理。固定宽色带允许不同原值同色，不能承诺任意微差均可视觉区分。
2. 真实交互：当前悬停测试以直接投递 WM_MOUSEHOVER 和 Sleep 验证处理逻辑，尚不能证明实际鼠标调度、菜单间隙与子菜单路径、连续移动、失焦、滚轮和运行中读数一致性。按原 D 计划验证最小窗口、100/125/150/200% DPI、焦点、真实文件选择器、取消/损坏档、事务及回退。
3. 连续缩放与性能：检查标签跳动、重叠和拖动稳定性；量化 N32/N64 绘制、悬停、输入延迟、模拟吞吐及内存，依据实际瓶颈优化。测试日志中的 Sleep 不代表性能退化。
4. 用户使用最新版 observer_viewer_hover.exe 进行实际体验，原程序未覆盖。保留可调整的布局，不新增固定按钮规则。

C 阶段认可，D 按原计划继续验证和修正。W4-4、W4-5 原路线及长期稳定性工作保留，尚未验收或放行。无新增物性授权。
