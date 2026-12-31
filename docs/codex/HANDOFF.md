# Observer 交接｜UI 重构 C 顶栏展开菜单已更新，等待独立验收

- 项目 D:\观察者项目，工具链 D:\ObserverEnv。本地无 Git 元数据，先核对 [开发分支](https://github.com/waiwaiwsi/Observer/tree/codex/observer-implementation-plan) 与 main，两处都查 GPT，dot 看 main。
- A、B 已审，用户确认继续。C 原版 75f521f，[报告与截图](planet/ui-rebuild-c.md)，[45/45](planet/ui-c-tests.txt)，运行 build-ui-c\src\planet\observer_viewer.exe。旧 build-ui-b 与 build-w4c 保留。各运行目录存档独立，勿搬动用户档案。
- 先读开发分支 docs/chatgpt/ui-rebuild-plan.md、ui-rebuild-b-acceptance.md 及最新意见，[专项设计](planet/w4-3-ui-improvement-design.md)、[Skill](skills/observer-ui-design/SKILL.md) 和 main 的用户反馈、dot 审查。
- 最新用户要求已落实，主页移除三行常驻说明，顶部仅显示“帮助”。帮助 → 观察地图含原值、插值、悬停及固定说明，另有模拟时间、世界与存档、区域与历史、键盘快捷键。新版沿用 build-ui-c 入口，[回归 45/45](planet/ui-help-tests.txt)，ui.atlas 验证五个分类及返回焦点。原 C 报告截图早于此修改。
- 用户最新修改优先于 C 原布局。取消右栏进阶按钮及提示，仅保留顶栏模式切换与原 Tab。顶栏世界操作 → 保存、载入、新建、重置，载入和新建有子菜单。保留重置确认及顶栏保存状态。[测试 45/45](planet/ui-world-tests.txt)。
- 最新调整：世界操作和帮助均为顶栏下拉、向左展开。世界操作仅悬停显示解释，点击外部收起。新版 observer_viewer.exe，[测试 45/45](planet/ui-dropdown-tests.txt)。
- 本轮最新入口 build-ui-c\src\planet\observer_viewer_hover.exe（原程序运行中，未覆盖）。按用户要求取消图层通用提示，其他提示延时 1 秒，氮气柱压入口及读数限进阶，覆盖早期普通模式要求。[回归 45/45](planet/ui-hover-tests.txt)。
- C 已实现世界操作分组、帮助、提示、原值查询、地图分级和标签限量。待用户体验及 GPT、dot 审查。D 补性能、DPI、文件与焦点等矩阵，关注连续缩放跳字和悬停重绘。未提前启动 W4-4、W4-5。
- 仅改 Codex 所有文件。保留 C++/Win32/GDI、真实物理、历史和存档。按批准阶段推进，交接原位更新版本、证据、待办和授权边界。
