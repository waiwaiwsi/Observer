# UI 重构阶段 C · 主界面与地图

[源码 75f521f](https://github.com/waiwaiwsi/Observer/commit/75f521fce74bec28b04ad318bef450a45689302d) · [测试日志](ui-c-tests.txt) · [B 验收](../../chatgpt/ui-rebuild-b-acceptance.md)

## 七项反馈与实机图

旧图使用 B 源码加同一取景测试入口重编。新旧均为 Windows Release 隐藏窗口 GDI 离屏绘制转 PNG，同初始参数、种子、时刻、镜头和缩放。布局改变了可用宽度。关闭标注时保留线。

|场景|原版|新版|无数字|
|---|---|---|---|
|湿润高程全景|[旧](ui-c-images/old-0-0-far.png)|[新](ui-c-images/0-0-far.png)|[仅线](ui-c-images/0-0-far-bare.png)|
|湿润高程 3.2×|[旧](ui-c-images/old-0-0-near.png)|[新](ui-c-images/0-0-near.png)|[仅线](ui-c-images/0-0-near-bare.png)|
|海洋液深全景|[旧](ui-c-images/old-2-3-far.png)|[新](ui-c-images/2-3-far.png)|[仅线](ui-c-images/2-3-far-bare.png)|
|海洋液深 3.2×|[旧](ui-c-images/old-2-3-near.png)|[新](ui-c-images/2-3-near.png)|[仅线](ui-c-images/2-3-near-bare.png)|

1. 高程。按 bedM 固定分段，色带和[分级表](ui-c-images/bands.png)共用 bands.hpp，负值不推断有水。
2. 等高标注。仅主线标数，同值最多一次。GDI 度量，避让球缘、固定选区、提示、其他标签。拖动暂隐。按视口和缩放限制数量。
3. 液深。按 depthM 浅亮深暗，海洋常见 3500–4500 m 细分。干区、痕量、缺测及超界分离。保留温压合同。
4. 等深标注。共用同一排版。左栏循环自动、仅线、隐藏。区域原值可由[悬停和固定区](ui-c-images/reading.png)核查。
5. 控件。顶部模式、时钟、播放与[帮助页](ui-c-images/help.png)，左栏图层及世界操作，右栏随图层突出当前区域原值。[进阶模式](ui-c-images/advanced.png)继承观察上下文。沿用 B 选择和按钮，增加 section、field、tip、menu。原键位保留。
6. 存取。左下集中保存、载入最新或指定档、新建。新建标尚未保存，保存后显示文件来源。最新载入标来源类型，指定载入显示文件名，长名仅显示前 20 字符。失败与回退提示独立保留，可关闭。
7. 重置。常显文字，去掉入口警告和确认警告图标，默认取消，仍用原始配置与事务式替换。

## 复验

修改 src/planet 下 viewer.cpp、controls.hpp、bands.hpp、globe.cpp、CMakeLists.txt。未改模拟及档案格式。另交报告、日志、截图及交接文档。LLVM MinGW Clang 23.1.8，CMake/Ninja Release。根目录执行 src/planet/build-windows.ps1 -Offline -BuildDir build-ui-c-check 即可独立构建复跑。--atlas 会写入同名截图，仅在独立测试目录运行。

45/45，11.13 秒。ui.atlas 1.93 秒，四预设各默认和 seed+1，地形、液深、温度、气压，1× 和 3.2×，检查 PlanetState 不变、标签数量和矩形相交，另测深度分级样点、帮助返回焦点。ui.controls 1.65 秒，覆盖禁用后焦点回归、失败后悬停、创建保存推进再载入，延续 B 隔离档案测试。未以截图代替人工体验。

限制：标签取可用主线段候选，尚未做整条连通曲线排序及连续缩放稳定性量化。高频移动仍可能触发全图重绘。图例为非等距分级，色块宽度不代表米数。D 待测跨 DPI、窄窗口、辅助功能、真实文件对话框与损坏档、菜单焦点、长时压力、内存、绘制和输入耗时及模拟吞吐。用户实际可读性待确认。未开启 W4-4。

exe SHA256 0F187ADEC11BD2360318DEF269F0E566049154D3C3B0FAEF823216421C09EC31
