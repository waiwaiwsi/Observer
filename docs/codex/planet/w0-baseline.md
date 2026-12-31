# W0 开工记录 · 2026-12-31

主线依据 [正式计划](https://github.com/waiwaiwsi/Observer/blob/487387a0d17da9262549ec021bc175060df7ca36/docs/chatgpt/planet-development-plan.md) §1–2、同版 P0–P5 总验收、P5 交接及通用资源规范。用户已授权 W0，交付后等 ChatGPT 验收。

工作分支 codex/observer-implementation-plan @ 8d128125e0f1eb35628b20da470137b3335c3166。D:/观察者项目 是无 .git 的工作目录，未宣称 git status 干净。git hash-object --no-filters 核对 CMakeLists.txt 与 src、tests 共 13 个文件全部匹配分支对象。旧构建目录保留。Clang 23.1.8，CMake 4.5.2，Ninja 1.13.2，C++20，Windows Release。新 build-w0 目录执行 cmake -S . -B build-w0 -G Ninja -DCMAKE_BUILD_TYPE=Release、cmake --build build-w0 -j3、ctest --test-dir build-w0 --output-on-failure。基线 M0 7、A 6、B 2，全过，耗时 6.57 秒。

1. 仅在自有根构建入口追加子目录。src/planet/ 新增独立模块和无头生成入口，tests/planet/ 新增测试，docs/codex/planet/ 提交证据。
2. 先做整数角点配对的六面球网格，检验跨面、面积和唯一边。再做版本配置、独立种子流与锁定、球面地形、按 mol 的有限库存和 CLI。
3. 固定干岩、含水、全覆盖和液态甲烷候选；测复现、派生量冲突、零库存、物性边界和总量。重点防止接缝重复、锁定漂移和把配置量重复算成库存。只做初态，不启动 W1，不引入新运行库。
