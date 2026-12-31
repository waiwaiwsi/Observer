# W4 第一阶段 · 提请验收

[固定代码 9719f33354e52714361d985505f1a09b20c6529f](https://github.com/waiwaiwsi/Observer/commit/9719f33354e52714361d985505f1a09b20c6529f) · [协议](w4-1-baseline.md) · [24 组原始数据](w4-1-measurements.csv) · [回归日志](w4-1-tests.txt)

按 [ChatGPT §6](https://github.com/waiwaiwsi/Observer/blob/72fe470de561f9ae4290b78b460c47a9c2512055/docs/chatgpt/dual-mode-design-review.md) 和 [dot 补充](https://github.com/waiwaiwsi/Observer/blob/72fe470de561f9ae4290b78b460c47a9c2512055/docs/dot/planet/dual-mode-design-review.md) 固定原始对照。新增只读字段解释、专项测试和独立基准程序。未改变 W3 物理、绘制、存档或窗口，未接入模式切换。

## 复验

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\src\planet\build-windows.ps1 -Offline -BuildDir build-w4a
.\build-w4a\src\planet\fields_test.exe
.\build-w4a\src\planet\observer_baseline.exe
.\build-w4a\src\planet\observer_viewer.exe
~~~

本机 Windows 11 26100，Ryzen 7 8840HX，系统可见内存 15958380 KiB，检测到 RTX 5060 Laptop 与核显。Clang 23.1.8 Release，单线程 CPU。不使用 GPU 物理。旧套件 39/39，新套件 40/40，5.20 s。首次编译基准时临时快照不能绑定非常量引用，改用只读引用后测量。

## 快照字段

[fields.hpp](../../../src/planet/fields.hpp) 中 describe 提供中文名、单位与来源，query 按世界内 RegionId 读取原值，range 仅统计有效样本。地形和液深 m，地温与可选气温 K，氮气柱压 Pa，日照 W/m²，面积 m²，四物种及当前唯一可凝物的三相库存 mol。区域法向、模拟秒、累计账本和配置继续取同一 Snapshot。恒星方向尚未直接进入快照，季节展示前须从同刻真实几何补齐。历史仍按标记样本独立读取。

- 无气层的零柱压、无液区零深度保留原值并排除出相应等值线范围。不存在气层时气温为空。真实零库存仍有效。无可凝物时分相不适用，甲烷固相和湿度不支持，缺测与非有限值另列。步进拒绝是操作结果，不能覆盖最后有效快照。
- N16 专项实测有效压力区 dry 0，其余均为 1536 且均压；有效液区 dry 0、wet 469、methane 605、ocean 1536。均匀判据为极差不超过 64 倍 double 机器精度乘最大绝对值，仅判舍入噪声。另测常数、0.04 K、5 K、缺项与非有限值。此处只验证原数值，颜色回归留第三阶段。

## 实测

三次中位数。每次 144 步，观测组生成 18 帧，单帧列取各次累计耗时除以 18 后的中位数。原始 CSV 的 snapshot_ms、raster_ms 为整次累计。所有成对运行的 PlanetState 与 Ledger 严格相等。

|世界|N|纯模拟 ms|含观测 ms|快照 ms/帧|绘图 ms/帧|终点地温极差 K|
|---|---:|---:|---:|---:|---:|---:|
|dry|32|52.95|146.21|0.782|4.052|3.748112|
|wet|32|98.92|186.59|0.736|3.965|4.337194|
|ocean|32|83.50|160.60|0.733|3.864|0.002214|
|methane|32|74.08|153.78|0.621|3.942|0.050002|
|dry|64|182.00|339.57|2.988|4.337|3.833845|
|wet|64|683.92|817.45|2.953|4.414|4.425174|
|ocean|64|681.56|755.25|2.875|4.137|0.002270|
|methane|64|656.13|789.91|2.528|4.304|0.052222|

N64 海洋世界实测极差仅约 0.00227 K，W3 逐帧拉伸会使微小差异占满色谱。保留该实测与审查提出的 0.04 K 合成反例。后续应将真实极差、绝对色域和等值线间隔分开，不能用舍入后读数相减。

固定顺序先无头再观测，后台负载与功耗模式未锁定。观测时间含原版 CPU 球面栅格，未含 GDI 窗口、消息等待和用户操作，不推算帧率。此为基线，完整性能、DPI、长期数值稳定、内存、磁盘、历史和恢复验证仍待后续阶段。等待本阶段审查。
