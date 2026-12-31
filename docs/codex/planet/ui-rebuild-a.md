# Observer UI 重构 A · 代码审计与实施准备

[总计划](../../chatgpt/ui-rebuild-plan.md)及[有条件通过意见](../../chatgpt/w4-3-ui-improvement-design-acceptance.md)见开发分支 fa1f7e2。源码 4d2be0a，沿用 C++20、Win32/GDI。交付仅新增本文并更新上级 HANDOFF.md。B–D 尚未实施，原 W4-3 体验仍待验。

## 依据与取舍

- [Observer Skill](../skills/observer-ui-design/SKILL.md)和[规范](../skills/observer-ui-design/references/observer-ui-standard.md) §1–5 决定命令分组、同帧读数、取消语义及焦点返回。采用[专项设计](w4-3-ui-improvement-design.md)和 [dot 意见](https://github.com/waiwaiwsi/Observer/blob/55a138dce44a0fc8cfa187289b6f9c3e44bbb5c2/docs/dot/planet/w4-3-ui-improvement-review.md)，分级和标签预算保留为试验参数。
- 项目未定位另两项安装包，按规范链接查阅上游相关章节，未安装。[Hallmark](https://github.com/mHalo/hallmark-skill/blob/main/SKILL.md) blob 3af4881 的层级与克制自审用于旧截图。左栏预设和图层外形相同却有完全不同的后果，移出预设，保留地图空间。底部成功反馈就地更新，不叠通知。[Emil](https://github.com/emilkowalski/skills/blob/main/skills/emil-design-eng/SKILL.md) blob b2eadde 的频率判断用于键盘、切层和拖动，立即响应，不插入过渡帧。提示贴近触发点，离开或拖动即撤销。未定位单独市场报告。

## 现有依赖与风险

[viewer.cpp](../../../src/planet/viewer.cpp) 行号按上述源码。

~~~text
窗口创建 → ShowWindow / SetTimer(250ms) → GetMessage / DispatchMessage
  WM_TIMER → advance → Session → refresh → shared_ptr<const Snapshot>
  WM_PAINT → paint 双缓冲 → draw → Globe.render / pick 缓冲 + 图例 + 右栏 + buttons
  WM_LBUTTONDOWN → buttons 热区 → action → menu / save / confirm / Session
  WM_KEYDOWN → mode 或 action     WM_CLOSE → confirm → DestroyWindow → WM_DESTROY
  WM_MOUSEMOVE → 按钮 help 或旋转    WM_LBUTTONUP → pick → choose
~~~

复用 Canvas 文本与绘图、Session 单一时钟、fields.hpp 字段合同、globe.cpp 网格与拾取、已有归档和 restart 临时构建。保留模式切换与历史游标。右栏历史读 tracks，必须单列样本时刻。

1. 高风险。157–200 行 a>=30 都可能索引预设，新命令不能直接追加数字。指定载入和新建先替换 world 再 resetView，异常可能走 480 行全局暂停。改用显式命令和有界预设参数，预建快照及视图后一次提交，局部处理失败。独立临时目录注入损坏档、前置保存失败及视图构建失败，逐项检查原会话、速度、dirty 和旧文件。
2. 444–475 行按下即执行，非按钮处均可能拖球，滚轮未限定区域，S 长按可重复保存。按下捕获，同一有效目标释放才执行，丢捕获、失焦、移出释放取消。仅地图接受旋转缩放。键盘与鼠标统一分发，保留 Tab、空格、右箭头、S 和数字键，迁移另审。
3. 计时推进后到重绘前，旧 pick 缓冲可能配新 snap。保留已显示帧的快照、世界代号、投影和拾取表，换世界或尺寸变化立即失效。测试在移动和释放间插入计时与重绘，悬停不写固定选区，拖动不误选。

## [原反馈](https://github.com/waiwaiwsi/Observer/blob/main/docs/user-feedback/verbatim-feedback-2026-12-31.md)对应验收

|问题|原因|调整及验证|
|---|---|---|
|高程难读|globe.cpp 连续宽色域|bedM 分层，图例共表，关数字对照高低|
|高程数字多|draw 逐线段排字|沿连通主线采样，实测字框，旋转及缩放检查遮挡和跳字|
|深度难辨|0–10000 m 线性映射|depthM 非等距浅亮深暗，跨种子核对原格、像素、图例，干区、痕量、缺测分开|
|深度数字多|固定 116×78 排斥及 60×18 背景|按视口和 DPI 限量，可关闭，避开边缘、选区和浮层，近景重叠为零|
|按钮零散|204 行局部 lambda 混合布局和事件|统一工具栏及选择组，两模式验证键鼠与禁用|
|存取孤立|顶部与左栏分割世界操作|同组保存、最新或指定载入、新建，首次使用记录误点|
|重置隐蔽|144 行帮助菜单内|常显文字，确认默认取消，Esc、失败、重复重置核对状态与文件|

## B 接口草案与 C 布局

拟放 src/planet/ui/。业务只传稳定 ID、内容、可用性和回调。组件按主题及 DPI 度量，布局分配矩形，同一矩形绘制与命中。每帧更新内容，跨帧按 ID 保存焦点、悬停、捕获和返回点，消失时回父组。选中态从业务读取。

|模块及草案|调用例与约定|
|---|---|
|controls · button(cmd,variant), choice(group,items,current), toggle(cmd,on)|保存与标记，模式与图层，增强与标签。主次、文字、危险、禁用共用状态机。方向键限组内，Enter 激活，禁用不分发|
|commands · dispatch(id,args), menu(anchor,items), confirm(request)|载入和新建下拉，菜单支持上下文锚点，Esc 返回，确认隔离输入并阻断补步。原生文件选择器保留|
|layout · toolbar(groups), panel(title,rows), section(id,open)|顶部时间与世界操作，左侧图层，中央球面，右侧选区及折叠历史。窄窗先折叠低频详情，保留四图、暂停、时刻、重置|
|feedback · field(value,unit,validity,time), hint(anchor,text), status(result)|浮层及固定读数共用。操作说明与快捷键由命令生成可聚焦的帮助页，替换说明弹窗，失败信息不被悬停覆盖|
|maps · classify(field,value), labels(frame,reserved), inspect(frame,point)|分级与图例同源，线值标插值，点击返回原值。保持温度绝对尺度及气压均匀语义|

当前没有多选研究集合、搜索、文本编辑、滑块或表格业务，暂缓。区域 ID 数值定位随实际导航需求接入，研究表和比较留 W4-4。

## 证据与推进顺序

本轮核对本地 31 个星球工程文件及根 CMake 与开发基线一致。查看 build-w4c/gallery 既有 [地形](w4-3-images/terrain.png) 和 [液深](w4-3-images/depth.png) 同名 BMP，前者多处同值重复，后者暗色难读。均为旧版证据，未拍摄新 UI。实跑已有 Release 的 build-w4c/src/planet/maps_test.exe，进程 PATH 前置 D:\ObserverEnv\llvm\bin，退出 0。

~~~text
delta=0 pixel=10545629 lines=0
delta=5e-14 pixel=10545629 lines=0
delta=1e-08 pixel=10545629 lines=0
delta=0.0001 pixel=10545629 lines=0
delta=0.04 pixel=10545629 lines=0
delta=8 pixel=10741721 lines=12
ocean N64 delta_K=0.00227016
~~~

- B 先固定旧版性能和交互对照，再实现控件与分发。模式和图层、保存和标记各接两处。检查移出释放、失焦、长按和禁用，保留现有窗口自动化。
- C 分批接入工具栏、面板和帮助，再接色带、标注与查询。四预设多种子，海洋及湿润同镜头同快照全局和放大开关标签对照。普通和进阶保持同一世界。
- D 完整构建和回归，100/125/150/200% DPI 与窄窗，旧档、取消、异常和重复操作。分测绘制、输入延迟和模拟吞吐，比较相同步序列状态、历史及账本。提交截图、原始日志、组件示例和人工验收结果。W4-5 长稳、存储及恢复另验。

旧版 [43 项日志](w4-3-tests.txt) 仅作历史参考。本阶段未改程序、未重编或重跑全套。上述风险来自静态审计，尚未注入故障复现。
