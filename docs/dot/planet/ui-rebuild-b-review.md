# Observer UI 重构阶段 B｜dot 独立验收

2026-12-31 17:46（北京时间）。固定源码 [d5153ba4521eeb3d277c7dfc2eb8a31a590fa484](https://github.com/waiwaiwsi/Observer/commit/d5153ba4521eeb3d277c7dfc2eb8a31a590fa484)，Codex [交付报告](https://github.com/waiwaiwsi/Observer/blob/2fa2294eca67e25ddf8fc0aff234f98f5d11889c/docs/codex/planet/ui-rebuild-b.md)、[44项日志](https://github.com/waiwaiwsi/Observer/blob/2fa2294eca67e25ddf8fc0aff234f98f5d11889c/docs/codex/planet/ui-b-tests.txt)，参照 [A 的 GPT 验收](https://github.com/waiwaiwsi/Observer/blob/2fa2294eca67e25ddf8fc0aff234f98f5d11889c/docs/chatgpt/ui-rebuild-a-acceptance.md)与[dot A 审查](ui-rebuild-a-review.md)。

**结论：B 有条件通过，支持进入 C 主界面重构。** 已建立实际可复用的基础按钮/互斥选择及命令分发，不是只交组件清单。其他高层布局、菜单/字段/提示通用接口、主题完善、实际地图与界面体验仍须 C/D 交付并验证。不是完整 UI 库终验，不代替 GPT 或用户签收。

## 一、独立复验

- 实机目标 Windows 项目源文件（src/planet、tests/planet 加根 CMakeLists）33/33 与固定源码的 Git blob 一致。
- 两个现存 Release viewer 二进制的 SHA256 均为 `F159ED09186CD2B12D534159921508162F37A8A82148D4CAC2116737DC3516EA`，与 Codex 报告一致。
- dot 在实机执行现有二进制（非自行重编）：`--controls`、`--reset-test`、`--preview`、`--modes` 均退出 0；maps_test、fields_test、observer_test view、history 均退出 0，共 8 项。会写档/截图的测试在独立临时目录执行，测试自身临时存档，不读取或修改用户真实存档；另给 maps_test 进程临时补 LLVM PATH。
- 实际查看本次生成的 controls.bmp：温度图层可见焦点边框，普通模式选中，已标记按钮禁用。当前主布局仍是旧版，符合 B 阶段边界，并非对图像的最终满意度签收。
- maps 合成0、5e-14、1e-8、1e-4、0.04 K 中心像素同色 10545629，8 K 变化为10741721、12条线；N64海洋一日0.00227016 K。fields 四种预设有效性；view 四预设9层×18步状态精确一致；history 96区流入流出均1.0384e18 mol。没有改物理、归档、Globe 物理字段。
- Codex Windows 44/44（8.91s），新增 ui.controls（1.27s）。dot 独立运行以上 8 项，不将其写成独立全44项或独立重编。

## 二、真实组件及关键行为

|核查项|结论|
|---|---|
|控件复用|新增 controls.hpp（blob fbc66ecd34cf49905947df7904069d5ef90d3cbc），Controls::button 同一实现绘制/最小尺寸/命中/hover/down/focus/disabled，choice 调用 button。viewer.cpp L258–259、L290–291 模式/图层共用 choice；L265、L333 保存/标记共用 button，并实际显示禁用。L351 共享同命令但独立焦点 key，是真实调用而非截图。|
|命令边界|decode 限白名单1–24、30–33；新建只允许四个预设，未知ID拒绝。保留 Tab/空格/右箭头/S/数字；F6/Shift+F6 遍历，Enter 实际调用同命令。ui.controls 验证非法ID、鼠标移出释放、失焦、丢捕获、取消、F6/Enter、温度层、重复标记禁用、重复空格不触发。|
|时刻与点击|实际保留显示快照、相机、Globe拾取表与世界代号。插入计时消息后实时 snapshot 与 displayed 不同，测试检查原显示帧读数不变，点击选择原格，当前模拟正确推进600秒。B 底栏只展示高程与液深，后续按当前图层补齐。|
|事务保护|replace 先构建快照、合法初始选区及提示，再提交；Guard 阻断计时且清积压。测试新建取消、失败保存、成功保存后候选失败（保留合法档）、最新档候选失败及新建成功；reset-test 另检验旧档字节不变、实际两模式重置。文件选择器异常/真正损坏指定档还未独立覆盖。|
|基线与性能|Codex同机每项5次老新进程含启动中位数 preview 578→620ms (+7.3%)，modes 581→573ms (-1.4%)，两版序列有额外绘制差别，不能归因于控件；B不宣称无开销或交互FPS。D必须细分实际渲染、UI响应、模拟吞吐和内存。|

## 三、C/D 需完成的边界

1. B 只是第一批真实可调用基础控件。Theme 现有部分颜色、尺寸常量与 Canvas 绑定，仍未有完整主题、文本度量、共用菜单/面板/字段行/近旁提示/帮助页。C 在实际场景接入这些组件，保留简约、可调主题；无需为未来没有调用需求的表格、搜索、滑块造空壳。不能把当前按钮位置或风格定成永久规则。
2. C 应让原有七项用户反馈实际解决：真实地形与液深分层，标签避让与缩放、同帧查询，保存/载入/新建/重置清楚分组、重置直接可见、帮助页；真实四预设、多种子和视角对照（可加真实同宽色带或合成6100/7900m负对照）。标签关闭也可辨高低及深浅，图例/原值一致，不强行拉伸或虚构物理。
3. 源码 L386 仍由悬停 hint 取代 status；错误提示可能被覆盖，C将提示靠近触发点并确保失败与回退反馈不丢。已禁用时焦点由 finish 清零，后续验证焦点回归到合法控件/父组。方向键/Enter 若与既有单步等键位冲突，明确作用域，不静默改键。原生菜单焦点返回、指定文件对话框异常、全 DPI/窄窗口已明确未实测，D补齐；当前仅内部名称，不宣称已实现 UI Automation。
4. **一个存档状态细节**：replace 对载入和新建均设置 dirty=false（L181），新星球是尚未保存的世界，C应如实展示其身份/保存状态，不能给用户“已保存”印象。正常载入应标当前档，主动保存成功后后续操作失败的已有处理继续保留。测试磁盘档必须隔离。

C 应用实际组件重构，而不是另写一套按钮；D 再做整体体验、跨 DPI、性能和回归，W4-4/W4-5 原定工作仍保留。B 通过仅限阶段交付，并非已修完旧 W4-3 UI 问题。
