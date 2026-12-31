# Windows x64 · W0 构建与环境复建

在有 [W0 源码](https://github.com/waiwaiwsi/Observer/commit/6ab6db18faf0571030d3807e2c76970004dd1a6a) 的分支仓库根目录运行。Windows x64、64 位 PowerShell 5.1 或 7、系统自带 tar.exe，默认工具目录 D:\ObserverEnv。可用 -ToolRoot 指向另一个独立目录。无需管理员权限，不修改系统 PATH 或安全策略。

```powershell
powershell.exe -NoProfile -File .\src\planet\build-windows.ps1
.\build-planet\src\planet\observer_planet.exe wet --out wet-202
```

[构建脚本](../../../src/planet/build-windows.ps1)先检查版本。缺失时优先从 downloads 使用缓存，否则从[固定清单](../../../src/planet/windows-tools.json)的上游发布地址下载，校验 SHA-256 后解压安装。旧目录不完整、校验失败或工具版本不符时停止，不覆盖旧工具。已安装的工具检查版本，未对其每个二进制重新做供应链认证。安装后执行 Release 构建、完整 CTest 和一次干岩运行。指定 -SetupOnly 仅配置和验证。-Offline 禁用下载，-CacheDir 可指定缓存，-BuildDir 指定构建目录。

|工具|固定版本|用途与许可说明|
|---|---|---|
|[LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215)|20261215 UCRT x64，Clang 23.1.8|C++20 编译和链接。LLVM Apache-2.0 WITH LLVM-exception，MinGW-w64 各组件保留上游许可。|
|[CMake 与 CTest](https://github.com/Kitware/CMake/releases/tag/v4.5.2)|4.5.2|配置和测试，BSD-3-Clause 为主。|
|[Ninja](https://github.com/ninja-build/ninja/releases/tag/v1.13.2)|1.13.2|构建，Apache-2.0。|
|[MinGit](https://github.com/git-for-windows/git/releases/tag/v2.56.1.windows.2)|2.56.1.windows.2|版本核验与管理，Git GPLv2，附属工具各自许可。|

仓库只发布自有源码、配置、上游链接和日志，不重分发工具包。未新增第三方运行库。旧 B 的可选离线 JS 复算器需要 Node，W0 构建、测试及生成不依赖它。

## 本机实测

- 已有工具目录和 4 个 ZIP 校验一致。执行脚本 -Offline -BuildDir build-w0，21/21 通过。
- 单独创建空目录 D:\ObserverEnv\temp\w0-check-7affc3，指定 -ToolRoot 为该目录、-CacheDir D:\ObserverEnv\downloads、-Offline、-BuildDir 为隔离目录下 build。四个安装包按清单校验、安装、从零构建，21/21 通过。在线下载分支本轮未实测。测试副本约 1,035,850,210 字节，清理请求被系统策略拒绝，仍保留；默认脚本不依赖该副本。
- 首次从常规终端启动生成器失败，Windows 返回 −1073741515。仅对 MinGW 的 observer_planet 目标启用静态链接后，llvm-objdump 检查仅依赖 Windows 系统库，从未激活工具链的终端运行 --help 和四组导出成功。旧测试程序通过脚本配置的临时 PATH 运行。
- [完整验证记录](w0-tests.txt)。用户本人未手动复验。
