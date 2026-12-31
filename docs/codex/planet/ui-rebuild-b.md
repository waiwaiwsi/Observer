# UI 重构 B · 基础控件交付

[代码 d5153ba](https://github.com/waiwaiwsi/Observer/commit/d5153ba4521eeb3d277c7dfc2eb8a31a590fa484) · [A 验收](../../chatgpt/ui-rebuild-a-acceptance.md) · [原始输出](ui-b-tests.txt) · [实际窗口离屏绘制](ui-b.png)

## 组件调用

本次仅改 src/planet/controls.hpp、viewer.cpp 和该目录 CMakeLists.txt。保留 Win32/GDI、物理与归档。文档另含本报告、截图、日志和上级 HANDOFF。采用 A 审计的层级、无过渡键盘响应和安全取消规则。

~~~cpp
ui.choice(c,192,16,87,38,L"普通模式",21,!advanced);
ui.choice(c,29,advanced?422:314,150,30,L"氮气柱压",19,layer==Layer::pressure);
ui.button(c,x+264,16,59,38,L"保存",4);
ui.button(c,x+180,99,86,32,marked?L"已标记":L"＋ 标记",6,marked,!marked);
~~~

- Controls 依赖同翻译单元 Canvas 与调色常量。调用方传矩形、中文名、命令、选中与可用状态，可选独立焦点键（右栏进阶 122 对应命令 22）。choice 共用 button，互斥状态取业务值。Theme 管理字号、最小间距和填色。现有布局提供像素尺寸，组件设最小宽高并按同一矩形绘制、命中。完整文字测量和跨屏缩放待 C/D。
- 每帧重建 items，finish 清理消失的目标。F6/Shift+F6 循环跳过禁用项，Enter 执行，Esc 清焦点。保留原键位，过滤自动重复。鼠标按下捕获，移出释放、失焦或丢捕获取消。菜单返回保留有效焦点键。内部 name 可查，未接 UI Automation。
- action 入口 decode 白名单，旧整数调用保留。四个新建命令各自携带预设身份，无自由索引参数。替换前完成快照、选区和提示准备。失败保留原会话，主动保存已成功则明确说明。确认期间拦截计时并清掉积压。
- 保留已绘制 snap、相机、Globe 拾取表和世界代号。悬停底栏展示格号、时刻、高程和液深，点击按当前显示格选区。切换模式、尺寸或世界后失效。尚未实现 C 的完整分层、标签、近旁浮层、帮助页及工具栏重排，菜单与确认仍沿用原生路径。没有提前开发表格和搜索。

## 实测与复验

Windows Release，LLVM MinGW Clang 23.1.8，独立工作区 CMake/Ninja 全量构建。复验可在项目根使用 src/planet/build-windows.ps1 -Offline -BuildDir build-ui-b-check。运行 ctest --test-dir build-ui-b-check --output-on-failure。新测 ui.controls 对应 observer_viewer.exe --controls，独立工作目录内产生 viewer-preview.bmp。测试创建临时档，不使用用户存档。

44/44，8.91 秒，ui.controls 1.27 秒。controlsTest 通过真实 Win32 消息检查无效命令、四种取消、F6/Enter 切模式、点击模式与温度、禁用重复标记、保存、重复空格、按下与释放间计时、预设取消、阻塞写入、成功保存后注入候选失败、最新档加载候选失败与新建成功。另有 w4.reset、w4.modes、w3.window。截图为自动操作后设置温度焦点键的离屏输出。未人工完成菜单焦点返回、文件选择器异常、所有 DPI 或连续鼠标压力测试。

同机各 5 次，毫秒，含进程启动，全部退出 0。旧 build-w4c 保留。预览操作目的相同，新版对滚轮转换屏幕坐标，切层和读档后各补重绘。不能将差异直接归因于控件。

|入口|旧版|新版|中位数变化|
|---|---|---|---|
|--preview|862 582 578 535 555|719 685 544 620 609|578 → 620，+7.3%|
|--modes|581 585 546 607 552|573 604 524 596 515|581 → 573，−1.4%|

D 阶段另测绘制、交互延迟和模拟吞吐。悬停变化仍可能重绘整个球体，需重点测量。未签收整体 UI 或 W4-3。

新版 exe SHA256 F159ED09186CD2B12D534159921508162F37A8A82148D4CAC2116737DC3516EA
