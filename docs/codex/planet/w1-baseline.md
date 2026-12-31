# W1 实施拆分

2026-12-31 · [W0 签收](https://github.com/waiwaiwsi/Observer/blob/0233120f0feb989eccd2b0fb470b0eacd2c50198/docs/chatgpt/planet-w0-acceptance.md) · [执行计划 §3](https://github.com/waiwaiwsi/Observer/blob/0233120f0feb989eccd2b0fb470b0eacd2c50198/docs/chatgpt/planet-development-plan.md) · [P1 参考](https://github.com/waiwaiwsi/Observer/blob/0233120f0feb989eccd2b0fb470b0eacd2c50198/docs/dot/planet/p1-environment.md)

基线 codex/observer-implementation-plan @ 22ac6b3503af86728afaa43342afff53aa0c395a。工作目录无 .git，23 个源码、构建和测试文件的 Git 对象完全匹配。原 build-w0 复建 CTest 21/21 通过（7.58 s）。避开用户 my-wet-world、W0 导出及旧实验。新增 build-w1，沿用已有 Windows C++20 工具。

1. src/planet 下新增恒星几何、环境核心，扩展自有状态、CLI 与 CMake。tests/planet 下新增光照、热收支、控制、收敛和拒绝测试。
2. 固定物料，能量为热状态权威，按旧状态提交通量。限制快自转、近心和低热容的有效步长；检验跨面等量反号、单地表与可选大气，绝不通过裁剪掩盖失稳。
3. 以干岩和已有气层的世界分别做小时步减半对照，固定终点比较全场，保留残差。文档、原始输出与验收申请在 docs/codex/planet。W2 相变、物种扩展和 W3 存档渲染不在本轮。
