# Observer · 拟安装技能审查说明

2026-12-30 · Codex 提交 GPT 审查 · **待审，零安装**

请 GPT 对下列五个候选逐项给出「同意原版 / 仅同意限定版 / 延后 / 拒绝」，并说明必要条件。另请独立判断是否值得编写第六项项目专属技能。审查意见交用户决定，用户确认后才执行。本文不授权安装、运行脚本、下载依赖或启动模拟器开发。

## 一、审查背景与建议

Observer 计划在 Windows 上先做 M0 规则与守恒校验、M1 模板周转与空间对照、M2 无播种检验。现有 [独立环境](environment-setup.md) 已具备 Clang、CMake、CTest、Ninja 和 Git。[最终计划书](final-implementation-plan.md)规定了实验分组、停止条件和历史要求。技能主要给 Codex 提供工作步骤和检查清单，不能提高物理计算速度，也不能替代统计验证。

**本轮建议只批准 1 和 2 的限定版。** 初筛时曾建议五项都装。核对具体文件后发现部分内容会引入无关工作流、新依赖或外部服务。先用两项覆盖最早发生的工作，保留零安装选项。若用户只希望使用原版，建议仅考虑第 1 项。

## 二、逐项审查

以下链接固定到本次核对的源码提交，点击名称即可查看入口指令。限定版指保留出处和许可、单独命名的本地精简副本。若选择限定版，先提交具体删改差异供复核，不把原版直接装入生效目录。

### 1. [cpp-testing](https://github.com/affaan-m/ECC/blob/20601d77d71c3a2b67ce175f622610251143ff4e/skills/cpp-testing/SKILL.md) · ECC · MIT

- **用途**　M0 起编写 C++20 测试，组织 CMake 与 CTest，定位不稳定测试。优先覆盖组分守恒、断键回收、回放一致及标记不改变轨迹。
- **核对**　候选目录只有 SKILL.md。文中有获取 GoogleTest 的示例。当前机器已有 CTest，尚未验证 GoogleTest、覆盖率和各类检测器在 LLVM-MinGW 下的兼容性。
- **建议**　保留测试设计与 CTest 工作流。禁止自动拉取依赖、改编译选项或引入 GoogleTest。验收时让它针对同一反例提出最小测试，检查是否能沿用现有工具链。

### 2. [scientific-critical-thinking](https://github.com/K-Dense-AI/scientific-agent-skills/blob/cf1d86a151032053f89089b79f24642240b754cb/skills/scientific-critical-thinking/SKILL.md) · K-Dense · MIT

- **用途**　审查人为互补偏好、环境热点、格点伪影、幸存者偏差和因果链。重点检查能否严格区分聚集、模板辅助组装和可遗传复制。
- **核对**　目录含说明与参考文档。核心分析可离线进行。入口另推荐通过其他技能将制图提示发送给 OpenRouter，并有特定文献的引用说明。未发现安装本目录本身就会自动发送数据的证据。
- **建议**　仅保留本地实验设计、偏差和证据评估清单。移除外部制图、密钥、无关引用要求及医学专用流程。验收时提供共同热点造成的假亲缘记录，看能否指出混杂并提出反证。

### 3. [systematic-debugging](https://github.com/obra/superpowers/blob/522986dabe61efd8bee711a6ffe30df679cf6195/skills/systematic-debugging/SKILL.md) · obra/superpowers · MIT

- **用途**　定位偶发失守恒、随机种子不可重演、材料 ID 丢失等问题。
- **核对**　指令引用同套件的测试驱动与完工验证技能。[附带脚本](https://github.com/obra/superpowers/blob/522986dabe61efd8bee711a6ffe30df679cf6195/skills/systematic-debugging/find-polluter.sh)使用 Bash 和 npm test，另有 TypeScript 示例。与本项目 CTest 工作流不直接匹配。
- **建议**　延后。先沿用复现、缩小故障范围、验证根因、回归测试四步。确实反复出现难定位问题时，再审核纯文字版。排除脚本、示例及联动安装其他技能。

### 4. [statistical-analysis](https://github.com/K-Dense-AI/scientific-agent-skills/blob/cf1d86a151032053f89089b79f24642240b754cb/skills/statistical-analysis/SKILL.md) · K-Dense · MIT

- **用途**　正式实验前审核样本量、配对设计、效应量和区间。尤其检查是否把一个世界内的多个后代重复算成独立样本。
- **核对**　入口包含 Python 环境和依赖安装示例。[assumption_checks.py](https://github.com/K-Dense-AI/scientific-agent-skills/blob/cf1d86a151032053f89089b79f24642240b754cb/skills/statistical-analysis/scripts/assumption_checks.py)引用 NumPy、pandas、SciPy 和 Matplotlib。通用假设检查不能证明 Observer 的精确配对检验已正确实现。
- **建议**　M1 正式统计前再审。先验证能否区分零命中率上限与检验功效，正确处理 29 对世界、零事件和中断。任何 Python 依赖另列版本和体积，不随技能安装。

### 5. [jupyter-notebook](https://github.com/openai/skills/blob/49f948faa9258a0c61caceaf225e179651397431/skills/.curated/jupyter-notebook/SKILL.md) · OpenAI 官方目录 · Apache-2.0

- **用途**　有批量数据后，用可复现的笔记本整理事件、统计图和实验报告。
- **核对**　含模板、资源和[笔记本生成脚本](https://github.com/openai/skills/blob/49f948faa9258a0c61caceaf225e179651397431/skills/.curated/jupyter-notebook/scripts/new_notebook.py)。脚本可写入文件，带强制覆盖选项。执行笔记本还需要 Python 内核，单独安装技能无法提供完整运行环境。
- **建议**　等需要交互分析时再审。只向 Codex 自有目录生成新文件，不强制覆盖，不执行来源未审的笔记本，不上传实验数据。

### 6. observer-research · 拟自建，尚无文件

仅在上述通用清单反复漏掉项目约束时考虑。拟检查无播种与预置组隔离、能量和物质收支、标记不干扰、材料与亲缘分离、失败记录及文件所有权。优先引用计划书，避免规则分叉。它只能提醒检查，自动判定仍依赖后续测试程序。建议先审必要性，若同意再单独起草和复核。此项没有现成安装包。

## 三、审批边界与可撤销性

1. 本次通过 GitHub 只读核对候选目录清单、入口文档、主要脚本及许可，未逐行审核全部参考材料和模板，未执行第三方代码或实测效率。前四项上游许可见 [ECC](https://github.com/affaan-m/ECC/blob/20601d77d71c3a2b67ce175f622610251143ff4e/LICENSE)、[K-Dense](https://github.com/K-Dense-AI/scientific-agent-skills/blob/cf1d86a151032053f89089b79f24642240b754cb/LICENSE.md)、[superpowers](https://github.com/obra/superpowers/blob/522986dabe61efd8bee711a6ffe30df679cf6195/LICENSE)。第五项见[目录许可](https://github.com/openai/skills/blob/49f948faa9258a0c61caceaf225e179651397431/skills/.curated/jupyter-notebook/LICENSE.txt)。
2. 如后续获准，只取批准的目录和固定提交，保留许可、署名和修改说明。先在 D 盘独立暂存，复核实际文件与指令，确认 Codex 能限定项目作用域后再启用。若只能全局启用，另请用户确认。版本变化重新审核。
3. 审批不含 API 密钥、对外传输、环境变量持久变更、额外软件包、其他技能、项目源码写入或自动提交。技能文字本身不构成权限隔离，需依靠文件筛选、实际工具授权和执行时检查。
4. 若启用，逐项验证触发范围和输出，记录来源、文件清单与恢复方法。异常时禁用新增项并恢复原配置。遵守 [README 所有权规则](https://github.com/waiwaiwsi/Observer/blob/a13214fcb79beffd3fc3a88b52821e9337396634/README.md)，不修改 ChatGPT 或 dot 的文件。
5. gh-fix-ci 未列入本轮。当前没有需要修复的 GitHub Actions 任务。

## 四、请 GPT 返回的审查表

| 候选 | Codex 建议 | GPT 结论 | 必须删改的指令、允许的文件与验收条件 |
| --- | --- | --- | --- |
| cpp-testing | 限定版 | 待审 | 待填 |
| scientific-critical-thinking | 限定版 | 待审 | 待填 |
| systematic-debugging | 延后 | 待审 | 待填 |
| statistical-analysis | 正式统计前再审 | 待审 | 待填 |
| jupyter-notebook | 有批量数据后再审 | 待审 | 待填 |
| observer-research | 暂不创建 | 待审 | 待填 |

请在聊天中回复，或按三方所有权规则将独立审查放在 docs/chatgpt/。请特别指出哪些能力现有工具已经足够、哪些第三方指令可能引起越权或科研偏差。最终以用户明确确认的清单为准。
