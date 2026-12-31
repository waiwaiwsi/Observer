# W4 第二阶段 · 双模式切换提请验收

[固定代码 7d3ee02a09c8ad4a1fc2c55e4e8741c109fb7f98](https://github.com/waiwaiwsi/Observer/commit/7d3ee02a09c8ad4a1fc2c55e4e8741c109fb7f98) · [测试日志](w4-2-tests.txt)

已阅读 main 1bd199e 的 [ChatGPT](https://github.com/waiwaiwsi/Observer/blob/1bd199e05d6873f2cc3bc5f9c190328b594b63b7/docs/chatgpt/planet-w4-1-acceptance.md) 和 [dot](https://github.com/waiwaiwsi/Observer/blob/1bd199e05d6873f2cc3bc5f9c190328b594b63b7/docs/dot/planet/w4-1-acceptance-review.md) 验收。基线 6df0ac9，30 个工程文件 Git 对象一致，原套件 40/40。

## 交付与复验

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\src\planet\build-windows.ps1 -Offline -BuildDir build-w4b
.\build-w4b\src\planet\observer_viewer.exe
~~~

默认普通模式。点击顶部按钮、右侧深入查看或按 Tab 切换。普通模式五个环境层，增加选区氮气柱压与液体类型；进阶模式保留九层和物种、分相面板。地温、气压与分相使用第一阶段字段接口。仅改变显示选择，共用同一 App、Session 和快照。进阶沿用当前普通图层，返回恢复原普通图层。镜头、选区使用两边最新位置。查看过去样本时步进保持同一历史时刻，最新点则跟随模拟。

新世界或读档保留当前模式，重置镜头、选区、图层和历史偏移，仅使用新世界的标记。展示偏好不写入档案。未修改物理、随机过程、档案或球面算法。新目录下“载入最新”仅查本目录的 ObserverSaves；外部旧档用“打开”。

## 证据

Windows 11，8840HX，Release，完整 41/41，6.16 秒。新增 w4.modes 使用隐藏原生窗口，四预设 N32，速度 1、2、4、8 各测暂停与运行，共 32 组往返。切换时检查快照指针、状态、Ledger、历史、镜头、选区、速度、暂停及图层恢复。进阶中绘制库存层，Tab 返回。另在进阶发送定时消息后与同样标记的逐步对照比较，四场景各累计 16 步。运行期无随机数发生器或待处理事件；状态比较含配置种子。w3.window 另测 N64 按钮切换、保存、进阶加载、标记定位与历史翻页。

本阶段未验证独立旧版二进制生成的档案或所有 DPI。逐帧色标拉伸仍在，普通等值线、绝对色域及微温差回归留第三阶段，详细研究工具留第四阶段，长期性能与存储恢复留第五阶段。等待本阶段独立验收。
