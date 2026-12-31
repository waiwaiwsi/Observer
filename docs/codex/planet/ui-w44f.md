# W4-4f 区域表与比较中的零深度

针对 dot 增量复核，区域表的有效数值、升降序、比较差值和 CSV 共用同一规则。无液的深度为 0 m，可作为基准或目标。导出仍标 no_liquid。无气柱压与非有限值不参与计算。未更改物理、地图色标或存档。

Windows Release 全套 55/55，27.37 秒。regions 检查默认世界含干湿区的全量排序，csv 检查人为构建的 0、0.125 m、NaN 三行，双向差值、有效行数、单位及干区基准导出。原无气空值测试保留。详见 [原始输出](ui-w44f-tests.txt)。

程序 build-ui-w44f/src/planet/observer_viewer.exe，SHA256 1D028C5A93A7E90F8F2F5D1BC7EC18CF7DEDBEAB5CFA2226A005E7248338F8DE。高级面板跨 DPI 与实际操作仍待复核。仅本地交付。
