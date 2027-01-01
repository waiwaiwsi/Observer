# Observer 研究记录与本机复测

[研究结论和四档试用世界](研究结论.md) · 2027-01-01 · 对应 [W4-5u 源码](https://github.com/waiwaiwsi/Observer/tree/f33cab3579fb17111577eb6dad4ddc7720ca8928/src/planet)。本目录是独立试验，未修改主工程的构建、默认设置或安装。四个 .obs 均为原版格式的独立初态，支持用界面中的“世界操作 → 载入 → 选择存档文件”打开。

## 阅读顺序

**接下来做什么**　[按优先级排列的后续开发计划与调研清单](../observer-next-steps-2027-01-01.md) 包含 8 个开发阶段、20 项调研、逐项验收条件与整夜运行测试方法。

1. [从随机星球到演化树的需求复核](../Observer-从星球到演化树-需求复核-2027-01-01.md) 对照现版功能和待验证机制，覆盖物质来源、独立起源、谱系、捕食和灭绝。
2. [后台运行与星球史回查](../Observer-后台运行与星球史-2027-01-01.md) 说明如何在运行中追溯事件和解释未发现生命的情况，附 [24 轮原始测速记录](../observer-speed-w45u-2027-01-01.csv)。
3. [空间精度、局部环境与 45 亿年性能预算](研究结论.md) 区分论文中的研究尺度、现版星球实测与简化数值试验。文内可找到论文、程序源码和各组原始数据。
4. [四个可载入的试用世界](profiles/) 使用同一初始种子，依次为 192、144、96、72 公里档。请直接下载原始 .obs 文件，避免文本编辑器改变换行符。载入会切换当前世界。

## 交互示例

下列两组演示用于讨论产品设计。星球史使用虚构事件，星球大小使用假设的参数范围。GitHub 文件页展示源码，下载完整 HTML 预览后可在浏览器中打开。

| 示例 | 完整 HTML 预览 | 组件源码 | 显示检查 |
| --- | --- | --- | --- |
| 星球史回查 | [下载预览](visuals/history-preview.html) | [历史界面](visuals/observer-history.html) | [宽屏](visuals/check-wide.png) · [窄屏](visuals/check-narrow.png) |
| 星球大小 | [下载预览](visuals/size-preview.html) | [直径与半径对比](visuals/observer-planet-size.html) | [浅色宽屏](visuals/size-light-736.png) · [浅色窄屏](visuals/size-light-320.png) · [深色宽屏](visuals/size-dark-736.png) · [深色窄屏](visuals/size-dark-320.png) |

![星球史界面示意，使用虚构数据展示回查和后台时钟](visuals/check-wide.png)

## 复测方法

在本机项目根目录打开 PowerShell。先按下面命令编译到独立临时目录。关闭 WITH_OBSERVER 时只构建两个可以独立运行的数值算例。以下命令只往新建目录写入。

```powershell
$env:Path='D:\ObserverEnv\llvm\bin;D:\ObserverEnv\cmake\bin;D:\ObserverEnv\ninja;'+$env:Path
$source=(Resolve-Path 'docs\codex\planet\origin-scale-2027-01-01').Path
$testRoot=(New-Item -ItemType Directory -Path (Join-Path $env:TEMP ('ObserverScale-'+[guid]::NewGuid().ToString('N')))).FullName
$build=Join-Path $testRoot 'build'
cmake.exe -S $source -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DWITH_OBSERVER=ON '-DCMAKE_CXX_COMPILER=D:/ObserverEnv/llvm/bin/clang++.exe'
cmake.exe --build $build -j 3
ctest.exe --test-dir $build --output-on-failure
```

本机 Clang 23.1.8，Release。五项检查全部通过。复测时计时会随系统负载、温度和电源策略变化。可以在相同的 PowerShell 窗口运行以下命令。

```powershell
& "$build\local_probe.exe" errors
& "$build\local_probe.exe" cost
& "$build\long_probe.exe" errors
& "$build\long_probe.exe" cost
& "$build\mesh-probe.exe" 64 1 0 1 8
& "$build\mesh-probe.exe" 64 1 1 1 8
& "$build\coverage.exe"
```

要重算五组星球，每组在自己的临时目录运行。运行后用 Node.js 按球面面积对照。

```powershell
foreach($pair in '202,1','733,1','1976,1','202,1.5','202,0.5'){
    $seed,$radius=$pair.Split(',')
    $caseDir=New-Item -ItemType Directory -Path "$testRoot\world-$seed-$radius"
    Push-Location -LiteralPath $caseDir.FullName
    try{
        & "$build\sample.exe" $seed $radius | Set-Content -LiteralPath 'timing.csv' -Encoding ascii
        if($LASTEXITCODE -ne 0){throw 'sample failed'}
    }finally{Pop-Location}
}
node.exe "$source\regrid.mjs" $testRoot worlds | Set-Content -LiteralPath "$testRoot\world-errors.csv" -Encoding ascii
```

原始单世界对照 [regrid.csv](regrid.csv) 用 W4-5u 的 observer_planet.exe 导出。复测时，在新临时目录下对 N 取 16、32、64、96、128，步数 k 取 0、144，运行 `observer_planet.exe wet --n N --matter --dt 600 --steps k --out grid-N-k`，把 N、k 和输出名中的相应数字一并替换，然后执行 `node.exe "$source\regrid.mjs" $testRoot`。五组对照已覆盖同一默认世界的 N32、N64、N96 和 N128。

## 文件和计算口径

- [mesh-probe.cpp](mesh-probe.cpp) 使用原版 Viewer 的窗口绘制、调度和 Session。参数依次为 N、试次、进阶窗口开关、半径相对地球的倍率、每次调度的步数。设为 1 的开关使用 1280×830 隐藏窗口，液体深度层，标记 0、512、2048 区并比较，预绘一次。设为 0 的开关只测无标记 Session。每次启动新进程，推进 144 步。排除初始化、计时器等待和写盘。包含进阶窗口观察快照、绘制和 GDI 刷新。未测真实桌面交互延迟、远程桌面、最小化或长期降频。峰值工作集读于计时结束时，未包括事后的序列化。表中的“每次中位耗时”为各试次中位数的中位数，峰值取各试次最大，超时按超过 250 毫秒计数。
- [planet-mesh.csv](planet-mesh.csv) 和 [mesh48.csv](mesh48.csv) 覆盖 36 次模拟日。每个基准 N 的地球半径 8× 跑三组进阶和三组无界面，额外半径和低倍率各一次。相同 N 和半径的末态物质序列签名用于发现明显差异。签名基于当前 C++ 实现，只用于同版交叉检查。校验钟、样本数、元素与能量账。原始结果为直接链接本地 W4-5u 库的测量。另用本目录 CMake 从源文件重新编译，复核测试与存档。
- [sample.cpp](sample.cpp) 使用原版 Session，种子 202 直接使用 wet，733、1976 调用原版 reroll。另两个压力测试仅将 202 的半径乘 1.5 或 0.5、质量乘对应倍率的三次方，保持平均密度。表面物质初始总量等其他输入不同比例缩放。计时不含采样输出。35 次单日计算的元素相对漂移记录为零，最大能量相对残差约 3.26×10⁻¹³。[world-cost.csv](world-cost.csv)
- [regrid.mjs](regrid.mjs) 逐面用球面立体角的解析积分求重叠面积。把 N128 的温度按面积平均，把每个参照格的水摩尔数按重叠比例分摊。温差指标是面积加权平均绝对差，另记单格最大值。水分布差异为各格水量绝对差之和的一半除以全球总量。它表示对齐两组分布需要重新分配的水量比例。检查球面积、重叠面积、水量和同网格自比较。最后一列为同时覆盖参照格中 H₂O 库存正值与零值的粗格面积比例，不能当作真实海岸线。[world-errors.csv](world-errors.csv)
- [coverage.cpp](coverage.cpp) 使用原版 PlanetState::depth 和 coverage 统计实际液相深度。按格面积计权，记录低于 1 毫米区域的全部 H₂O 库存占比，并校验覆盖率和水量守恒。测试中另改平滑参数用于敏感性比较。正式程序和所附四个世界仍使用原版参数。[coverage.csv](coverage.csv)
- [profiles.cpp](profiles.cpp) 从相同 wet 初态生成四份暂停存档。verify 模式只读，先逐项比对原始状态，再以文件指定倍率运行合计 8 步，与直接单步 8 次的状态和收支比较，最后重读文件确认仍停在第 0 秒。CTest 已包含这项只读验证。[profiles.csv](profiles.csv)
- [local.cpp](local.cpp) 是无量纲二维被动扩散算例。无通量边界，五点差分与两阶段二阶显式时间推进，初始为 1 加上幅度 0.5 的 cos(mπx)cos(mπy) 单元平均值。m 分别取 1、4。终点 Dt/L²=1/(2π²m²)，扰动幅度为初值的 1/e。误差取最大绝对差除以解析解相对均值的最大偏差。每种格距另减半时间步，检查非负和均值守恒。成本试验每块用两个缓冲数组，单量单线程，先热身一次，再计七次，排除初始化和事后校验。16 个数值步仅用于比较计算成本，和窗口里的 600 秒没有对应关系。[local-errors.csv](local-errors.csv) · [local-cost.csv](local-cost.csv)
- [long.cpp](long.cpp) 是人造的两个储库，a+b=1，da/dt=(q−a)/τ，τ 为一百万年。q 为均值 0.5、振幅 0.2、周期两百万年的正弦函数，另在第 2,123,456,123 年起叠加长 120 年的脉冲。按步中点取外界输入，固定输入下指数推进。以连续解析解在计算节点上的最大误差除以稳态周期振幅，另单独核对扰动覆盖年数。只有两项均合格才通过。批量试验按区改变振幅，所有区相互独立，首区检查全过程，其余区核对终点和总量。不含地形、跨区通量、气候、存档、绘制或生命。[long-errors.csv](long-errors.csv) · [long-cost.csv](long-cost.csv)

这批算例可以定位哪些假设需要改进。数据尚不支持估算生命诞生的概率、时间或真实最小面积，也没有完成整夜稳定性试验。
