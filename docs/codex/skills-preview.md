# Observer 两项技能安装记录与原审阅稿

## 安装记录 · 2026-12-30

已安装于项目根目录下的 `.agents/skills/`。仅同步本文档，实际配置留在本机。Codex app-server 的 skills/list 强制刷新后，两个条目在本项目均返回 repo 和 enabled=true，父目录没有这两个条目。只读发现检查通过，未执行模拟或实际开发任务。独立 quick_validate 缺少 PyYAML，未安装额外依赖。

显式调用使用 `$observer-cpp-testing` 和 `$observer-scientific-critical-thinking`。撤销时仅将下列两个技能目录移出项目技能搜索路径，刷新后复查列表。

相对路径及 SHA-256

```text
observer-cpp-testing\LICENSE 326146379F01BB137C0A5D3C54770C1AA31076705C8B88A7F6B26A460F6221B2
observer-cpp-testing\SKILL.md F6B0D73033B3BCC74923EC8E4956E6D7A803C5BCB5FBC7748DAE32B213FE09A4
observer-cpp-testing\agents\openai.yaml 6873C5B45153C63C9448E547F1B6D7A4A01284BF168FFF8EC1219E5104B1A8C6
observer-scientific-critical-thinking\LICENSE 09B02A3C9DF3053C55531D503357A9C7CDE275970E6C3CEAA1DDF5F0E90B40C1
observer-scientific-critical-thinking\SKILL.md 4E9C2DC437AEE1B2BCF656F41647CA17F0F5953E088D1503763996E102CD5AD5
observer-scientific-critical-thinking\agents\openai.yaml 5DCEBA751CE8205AA3EAB71480A4AF21C12318F4012618BBDDFAFE1B102466E8
```

Codex 自有项目配置，仅在本项目安装。相对上游的改动为整体重写入口，增加中文界面元数据，原样附 MIT 许可。未引入上游脚本、参考目录、外部服务、自动安装和不适用的命令。

## observer-cpp-testing

[固定上游入口](https://github.com/affaan-m/ECC/blob/20601d77d71c3a2b67ce175f622610251143ff4e/skills/cpp-testing/SKILL.md) · 删去 GoogleTest 获取与平台示例，加入现有工具链和材料、亲缘双轨断言。

### SKILL.md

```text
---
name: observer-cpp-testing
description: 为 Observer 的 C++20 模拟设计 CTest 回归测试，定位守恒、身份与重演故障。
license: MIT
---

# Observer C++ 测试

先读现有 CMake 与 CTest 配置，沿用项目的 Clang 和 Ninja。按行为与预期结果命名测试，优先构造能单独复现故障的最小输入。

- 逐事件核对组分、活化与热量账，覆盖断键、解离、回收和边界转移。
- 粒子从 A 转入 B 后，A 的后代 C 可以没有该粒子。分别断言材料去向与生物亲缘。
- 同种子比较连续运行、恢复、晚标与观察开关下的物理摘要，保留灭绝分支。

仅在获准测试时用现有构建目录执行 CTest，先定位单项再跑回归。记录版本、种子、首个分歧事件、预期与实测。缺少环境时报告缺口。

仅限 Observer，遵守文件所有权。离线使用，不自动安装依赖、修改系统配置或传输数据。

改编自 affaan-m/ECC 的 cpp-testing，提交 20601d77d71c3a2b67ce175f622610251143ff4e。保留相关检查方法，重写为项目限定版。署名及许可见 LICENSE。
```

### LICENSE

```text
MIT License

Copyright (c) 2026 Affaan Mustafa

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### agents/openai.yaml

```text
interface:
  display_name: "Observer C++ 测试"
  short_description: "为 Observer 的 C++20 模拟设计 CTest 回归测试，定位守恒、身份与重演故障。"
  default_prompt: "请用 $observer-cpp-testing 给出最小回归测试方案。"
```

## observer-scientific-critical-thinking

[固定上游入口](https://github.com/K-Dense-AI/scientific-agent-skills/blob/cf1d86a151032053f89089b79f24642240b754cb/skills/scientific-critical-thinking/SKILL.md) · 删去医学流程、制图和引用要求，增加热点反例与独立世界检验。

### SKILL.md

```text
---
name: observer-scientific-critical-thinking
description: 审查 Observer 模拟的对照、偏差和可证伪性，区分组装、复制与遗传。
license: MIT
---

# Observer 科研审查

分列实际观察、解释、可推翻的假设和未知项。注明依据来自真实化学实验、理论、人工模拟或推测。

先按时间、接触和材料 ID 找候选，再检查相似度。区分聚集、模板辅助组装、产物独立释放和再次传递。可遗传演化还需可传的新差异和差异繁殖证据。

反例：同一资源热点可独立产生相似链。固定局部条件，比较同组成换序、无特异接触与无关扰动。若换序不改变后续排列，撤回顺序传递的强结论。

核对格点方向、周期镜像、连续空间复核及筛选偏差。保留灭绝、零结果和中断，独立世界才是重复单位。报告证据边界，人工模拟不能证明真实生命起源。

仅限 Observer，遵守文件所有权。离线使用，不自动安装依赖、修改系统配置或传输数据。

改编自 K-Dense-AI/scientific-agent-skills 的 scientific-critical-thinking，提交 cf1d86a151032053f89089b79f24642240b754cb。保留相关检查方法，重写为项目限定版。署名及许可见 LICENSE。
```

### LICENSE

```text
MIT License

Copyright (c) 2025 K-Dense Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.```

### agents/openai.yaml

```text
interface:
  display_name: "Observer 科研审查"
  short_description: "审查 Observer 模拟的对照、偏差和可证伪性，区分组装、复制与遗传。"
  default_prompt: "请用 $observer-scientific-critical-thinking 审查这组实验的混杂与反证。"
```
