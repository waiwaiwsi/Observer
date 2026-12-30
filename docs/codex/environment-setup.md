# Observer 第一阶段 · Windows x64 环境安装记录

2026-12-30 · Codex · 已完成本机工具链验收

对应[最终实施计划](final-implementation-plan.md)的无窗口 CPU 实验。环境位于 `D:\ObserverEnv`，含离线包和验收目录共约 1.24 GiB。采用便携 LLVM-MinGW UCRT，目标为 x86_64-w64-windows-gnu。未来若接入仅提供 MSVC 二进制的库，需要另外核对 ABI。未改系统 PATH，未安装 Visual Studio、CUDA 或可选科学计算框架。未执行 Observer 开发或模拟。

## 工具与官方安装包

四份 ZIP 均以 GitHub 上游发布资产的 SHA-256 逐一比对通过。离线副本保留在安装根目录的 downloads 下。LLVM 和 Git 的单连接下载中止后改为分段下载，合并校验通过才解压。

| 工具与下载链接 | 实测版本 | 离线文件 | SHA-256 |
| --- | --- | --- | --- |
| [LLVM-MinGW 20261215](https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-x86_64.zip) | Clang 23.1.8 | llvm.zip | `3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797` |
| [CMake / CTest](https://github.com/Kitware/CMake/releases/download/v4.5.2/cmake-4.5.2-windows-x86_64.zip) | 4.5.2 | cmake.zip | `146cb18047db605762c0ac1297fc52236d6d03ac0b866a40bbd680534d96d01d` |
| [Ninja](https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip) | 1.13.2 | ninja.zip | `07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65` |
| [MinGit](https://github.com/git-for-windows/git/releases/download/v2.56.1.windows.2/MinGit-2.56.1.2-64-bit.zip) | 2.56.1.windows.2 | mingit.zip | `e9a9cad9be796c049d2bf709aadb728d85615011675b8e0c67548bda66f30d28` |

## 启动和复验

双击 `D:\ObserverEnv\Observer-Shell.cmd`，或在 cmd 中执行下列命令。激活脚本切换到工具根目录，优先使用 llvm、cmake、ninja 和 git 子目录，将临时目录设为本环境的 temp，指定 clang、clang++ 和 Ninja。关闭专用终端后这些设置随之结束。

```bat
call D:\ObserverEnv\activate.cmd
where clang++
git --version
cmake -S check -B check/build -DCMAKE_BUILD_TYPE=Release
cmake --build check/build
ctest --test-dir check/build --output-on-failure
```

本机独立样例位于 `D:\ObserverEnv\check`，不放入项目源码。CMake 识别 C 和 C++ 编译器，Ninja 编译并链接使用 std::span 和 std::popcount 的 C++20 程序。CTest 两次均为 1/1 通过。Git 首选路径为 `D:\ObserverEnv\git\cmd\git.exe`。验收范围限于工具链，不代表项目性能或科学结论。仓库仅同步本记录。
