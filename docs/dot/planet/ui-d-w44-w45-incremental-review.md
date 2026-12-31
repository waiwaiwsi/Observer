# Observer｜D1–D3、W4-4a–d、W4-5a–c 独立阶段复核

2026-12-31 19:30 北京时间。固定审查点 [bc18f40e8b9833454ad732ddd76e6365dc37b569](https://github.com/waiwaiwsi/Observer/commit/bc18f40e8b9833454ad732ddd76e6365dc37b569)，前置 [C验收](ui-rebuild-c-review.md)、[GPT C验收](https://github.com/waiwaiwsi/Observer/blob/bc18f40e8b9833454ad732ddd76e6365dc37b569/docs/chatgpt/ui-rebuild-c-acceptance.md)。本轮十份增量报告和实现均审核；Codex 的交接记录称用户临时授权连续推进，dot 本报告为独立证据与意见，不替代用户授权或 GPT 签收，不启动开发。

**结论：D1–D3、W4-4a–d、W4-5a–c 各增量总体有条件认可。D、W4-4、W4-5 整体仍未完成，不应宣称首版最终验收。** D1 前次两项科学读数问题确已修复；区域固定快照、比较、CSV、历史温度和账本已经实际接入；多代恢复、容量保护和真实旧二进制存档兼容有独立复验证据。长期性能、历史导出和实际设备交互尚未封闭。

## 1. 证据与独立实机复验

- Codex 报告最后 [Windows 54/54，26.52秒](https://github.com/waiwaiwsi/Observer/blob/bc18f40e8b9833454ad732ddd76e6365dc37b569/docs/codex/planet/ui-w45c-tests.txt)。相对 C 基线，只变更展示层 viewer.cpp、controls.hpp、globe.cpp、CMake 与新增 soak 测试；未改变物理步、档案格式、字段权威来源。
- dot 在目标机核对根 CMake、src/planet、tests/planet 35路径，32/35与固定提交一致；本地 viewer.cpp、controls.hpp、src/planet/CMakeLists.txt 正在后续修改，不能把新工作区当作固定版本。D盘保留的 build-ui-w45c viewer SHA256 `D0AD129997FEAFD90EB8397682EBBB1E8EBCCCA8F8547D81BCAB79E05CE31397` 与 build-ui-w45b 完全相同；soak SHA256 `7464B44ACC48B363C1E850E69E0A913BE62F4CC358DD9C6DAEFFDDC41F986C91`。没有独立重建或编译证明，不声称当前工作区完全一致。
- 独立隔离运行固定阶段保留二进制：readout-test、layout-test、compare-test、regions-test、csv-test、analysis-test、controls、reset-test、atlas 共9项退出0；soak capacity、generations 两项退出0；旧 W3 专用测试档 w3-original.obs 的 w3-preview 续跑测试也退出0且文件哈希不变。共12/12；未独立复跑全部54项、picker、整周或一分钟基准。用户真存档、正在运行的开发程序与源码未改变。
- 实际离屏查看进阶界面，左栏出现同刻比较/区域表，右侧有标记、历史分析、账本；普通模式布局与世界操作菜单保留。图像不是用户人工交互证明。
- 独立多代实验重新生成36份存档（0/1/96标记×12），从每代恢复与权威状态、账本、历史精确一致；截短10–12代、残留13代临时目录，回退9代续跑、再发布13代不覆盖损坏代测试全部通过。12代累计字节 **8,960,992 / 9,116,883 / 23,358,744** 与 Codex 逐字节一致；96标记末档 13,920样本、2,993,820 B，本次保存/读入359.394/92.164 ms（Codex 425.888/103.456 ms），两次时延不是严控基准，证实保存可能明显阻塞交互。容量保护实机24576区、245760样本，下一整步拒绝且状态账本不变。旧 W3 测试档在1800秒起连续12步状态、账本、历史和调度等价，非全部旧档格式保证。

## 2. 逐项审查

|固定开发提交|审查结论与边界|
|---|---|
|[D1 e7f024c](https://github.com/waiwaiwsi/Observer/blob/e7f024ce169a6f72ad012e4a11a2fa57ff0c807d/docs/codex/planet/ui-d1.md)|通过专项。reading() 先查 status，无气与真实0压、无液与正痕量、无效分开；depthText 使用科学计数/痕量说明。原 C number() 已对小正数科学计数，因此旧风险主要在明确文案/图例，不应夸称原数值都错误。静止地图缓冲按快照、generation、选区、图层、镜头、增强和几何尺寸复用；文字焦点仍重画。40组像素/拾取对照由 Codex 验证，dot 专项退出0。N64悬停均值中位22.99→16.03ms，旋转21.51→25.68ms、步进7.27→8.40ms；不证明整体提速，保留交错复测。|
|[D2 4be5d02](https://github.com/waiwaiwsi/Observer/blob/4be5d02b3605836a99e626cef6392a1d5541d7bd/docs/codex/planet/ui-d2.md)|认可指定文件先解码候选后确认保存的事务，坏档不应触发前置保存，成功主动存档之后替换失败则合法存档保持。Codex 原生对话框取消/坏档/正常/回退47/47；dot本轮静态复核，未再次操控系统模态。保留权限错误、真实操作、跨屏和断电边界。|
|[D3 7ee22fd](https://github.com/waiwaiwsi/Observer/blob/7ee22fdfaab79df7eae4c3926d7cc1809c2d5374/docs/codex/planet/ui-d3.md)|有条件认可。按 DPI 换算同一绘制/命中，100/125/150/200% 矩阵+菜单间隙/失焦。实际 Windows 跨显示器、物理鼠标一秒延迟、清晰度和读屏仍未实测；最小窗需要在后续新增区域表、历史面板下复测全部页面而不是只测基础按钮。|
|[W4-4a e0b6c0b](https://github.com/waiwaiwsi/Observer/blob/e0b6c0b0e968971877ede193b0638e5185cdf61f/docs/codex/planet/ui-w44a.md)|同一权威快照最多4区、首区基准、压差hPa，缺失不可比较，换世界清集合/模式切换保留。实机专项通过；比较差值来源正确，建议同时显示基准原值或能直接找到对应原值，不把显示差值当归一化评分。|
|[W4-4b e70cbda](https://github.com/waiwaiwsi/Observer/blob/e70cbda081406d1f9aaf5e1f77ec3904d3d6b8fc/docs/codex/planet/ui-w44b.md)|固定快照表全量/有效/比较集，10行分页，排序原值而非舍入；点击区域带回当前世界，明确两时刻。实机通过。需要说明液深真零与缺失在分析排序中的区别：目前 noLiquid 的原值0可显示、导出，但排到非 valid 尾部且“仅有效值”过滤掉，和无气/不支持不同。建议用明确“仅有液区”语义或把零作为数值排序，勿暗示无液为缺测。|
|[W4-4c f9c57ab](https://github.com/waiwaiwsi/Observer/blob/f9c57ab9dff8ee8bb183db1a160942949293e8fc/docs/codex/planet/ui-w44c.md)|固定快照完整筛选行、排序一致、Pa与hPa单位明确、无气空值、干区零、UTF-8/最大数字精度、同目录临时发布不覆盖。实机专项通过。CSV 的种子/版本不是自定义配置唯一身份，明确不能复现世界。大表同步导出耗时与失败边界待测。|
|[W4-4d 4e997a4](https://github.com/waiwaiwsi/Observer/blob/4e997a40ed2a8b8a0977b194ef4de7998a0111ca/docs/codex/planet/ui-w44d.md)|温度历史最多145样本、显示横轴实际秒、局部纵轴标记，均温是同一地区样本算术平均并非全星球空间平均；累计流只对(起点,终点]、首样本无时段，独立查看实现正确。全球账本直读当前 snapshot，外部与内部分列；实机专项通过但未独立复算输出全部统计值。后续历史CSV用同一历史区、端点、窗口和明确单位核对，其他未记录字段绝不生成；若做全局平均温度必须面积加权。|
|[W4-5a 7b240c1](https://github.com/waiwaiwsi/Observer/blob/7b240c1454f58e2d04542cbceadd14f0342fc4dd/docs/codex/planet/ui-w45a.md)|Codex N64干岩/湿润/甲烷7模拟日、海洋仅1天；22次检查相对元素误差≤1.512e-16、能量相对残差≤6.957e-13，恢复续步一致。dot 容量独立复验通过。不是所有情景一周，更不是实机运行一周；海洋长程与持续内存仍欠证。|
|[W4-5b 173058c](https://github.com/waiwaiwsi/Observer/blob/173058c08c273e6f238a7aad35be2c4e8116bd7d/docs/codex/planet/ui-w45b.md)|dot 真实旧测试档独立复验通过，保留哈希。Codex 60s合成交互1171帧/234步、5秒窗口P95 23.21–38.54ms、最慢51.66ms、工作集峰值约41.15MiB，权威状态与同有效步对照一致；是合成GDI测量，非真实鼠标到画面延迟、非持续泄漏结论，期间另有编译负载。|
|[W4-5c bc18f40](https://github.com/waiwaiwsi/Observer/blob/bc18f40e8b9833454ad732ddd76e6365dc37b569/docs/codex/planet/ui-w45c.md)|独立36份多代测试收据完全复现，三损坏代回退与残留临时目录隔离均通过，存档增长透明；实际断电、满盘、跨盘/网络、并发写仍未证，不应一律承诺。继续使用同目录发布与有效代保护，不为降低磁盘开销擅删历史。|

## 3. 最终验收前优先补证

1. **高级分析真实性**：历史 CSV 与图上统计使用固定样本窗口，对原始温度/库存/四边流量逐行独立复算，验证初始无流量时段、缺口、历史光标和跟随最新语义；注明分相/气体历史若未记录只能标缺项。区域表“仅有效值”别混淆无液真零与缺测，比较和导出保留原值与单位。不要新增物性填表。
2. **D交互与可靠性**：新增所有高级面板纳入紧凑/跨DPI布局及实际设备鼠标/键盘、悬停、取消、焦点、滚轮、连续缩放；旧档/损坏/权限失败保留原世界、旧存档；长运行和崩溃/中断恢复以隔离测试为主。用户实际体验仍不可替代。
3. **W4-5原定性能与交付**：固定版本与 N32/N64 真实目标机、相同模拟步数和视角/动作交错测无头与GUI吞吐、CPU/线程、RAM峰值/长期趋势、GPU负载、磁盘写入、保存/查询/导出延迟；含四预设及一轮足够长的墙钟稳定性，海洋长程尚欠证。不要将一分钟短测或模拟周直接称为长稳。基于数据决定优化、无需提前引入多线程/GPU计算。最终清楚写明可用入口、配置范围、支持物种、温压及简化限制，首版不证明生命出现。

当前没有 D/W4-4/W4-5 最终正式报告，继续分阶段复核即可；本报告不批准新阶段、也不要求停止其他不相互冲突的工作。
