# W4-5t 自定义世界从初始化到图形观察

新增命令行 --viewer-world 目录，使用同一套 Session 生成暂停的初始 .obs，保留锁、种子与配置，沿用完整校验和代际发布。与运行、恢复、旧表格导出选项冲突时在写文件前拒绝。旧 --out 与 W2 matter.txt 行为保持原样。操作见 [试用指南](w4-scope.md)。

载入时按完整 Config 对照四个标准预设，其他配置显示为自定义星球，不再只按液体库存猜测预设。后续写入 ObserverSaves/custom，保留原文件。自定义世界共用该目录，载入最新按代号而非配置匹配。未提供图形参数编辑器或将既有 W2 动态检查点转换为 W3 的功能。

[Windows Release 57/57，31.07 秒及专项](ui-w45t-tests.txt)。w4.initial_world 以 N16 测试冲突选项、锁定地形与起伏后重随机、初始暂停、12 步连续状态账本一致。Windows 另通过原生选择器测试钩子载入同一 CLI 文件，验证标记和单步后在自定义目录重载，原文件仍为初态。ui.picker 复验自定义档损坏和锁定。交付的 N64 示例另行生成，初始液体覆盖约 60.76%。端到端窗口测试为自动化消息，并非用户操作验收。

build-ui-w45t/src/planet 下 SHA256
- observer_viewer.exe 02FFC7A293A7A2B05F93B280AE99552164D2B237EA17EEAA167F03A90F0344A8
- observer_planet.exe C21F03716784DB39FDBFABAE412E5A8F9869172943ADF10B1053E43B08E8C741
- Examples/world-000001.obs EA64E327168D4C688781F209BF1E4757291986E80B830AD7F20504CE0A3EED1B
