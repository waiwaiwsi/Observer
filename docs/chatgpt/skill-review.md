# Observer · Codex Skill 候选审查结论

**负责人：ChatGPT**  
**审查对象：** `docs/codex/skill-review-request.md`  
**状态：** 已完成审查；仅提供给用户和 Codex 的后续安装决策依据。本文件不执行安装，也不授权本次安装。

## 一、审查结论

建议后续由 Codex 在用户明确安排安装时，优先准备以下两个 Skill 的限定版：

1. `cpp-testing`：同意限定版。
2. `scientific-critical-thinking`：同意限定版。

其余候选暂缓，不建议本阶段安装：

- `systematic-debugging`：暂缓。其附带脚本和示例依赖 Bash/npm，与当前 Windows + LLVM-MinGW + CMake/CTest 工具链不完全匹配。当前可先采用其通用调试思路，不引入整套技能。
- `statistical-analysis`：M1 正式实验统计前重新评估。现在尚无足够实验数据，且其 Python 依赖不应随 Skill 自动安装。
- `jupyter-notebook`：有批量实验数据、确实需要交互式分析时再评估。Skill 本身不等于安装 Python 内核。
- `observer-research`：暂不创建。先观察通用 Skill 是否确实遗漏项目约束，避免过早维护重复规则。

## 二、两个建议 Skill 的限定范围

### 1. cpp-testing（限定版）

上游候选：  
https://github.com/affaan-m/ECC/tree/20601d77d71c3a2b67ce175f622610251143ff4e/skills/cpp-testing

建议保留：
- C++ 测试组织和测试命名原则。
- CMake / CTest 的测试工作流。
- 最小反例、回归测试和失败定位原则。
- 对确定性、守恒和身份追踪相关行为编写测试的提醒。

必须删除或禁用：
- 自动下载、安装或更新 GoogleTest 等依赖的指令。
- 未经单独批准的包管理器、网络下载和系统配置步骤。
- 假定项目使用 MSVC、Linux 或其他与当前工具链不符的固定命令。

Observer 适用的验收重点：
- 物质组分守恒和反应前后账目一致。
- 断键、解离、回收和能量记账。
- 固定随机种子下的确定性回放。
- 永久标记、观察器和谱系追踪不得改变模拟轨迹。
- 测试失败时提供可复现输入和最小反例。

当前工具链已有 CTest。不要仅为满足 Skill 示例而引入 GoogleTest。

### 2. scientific-critical-thinking（限定版）

上游候选：  
https://github.com/K-Dense-AI/scientific-agent-skills/tree/cf1d86a151032053f89089b79f24642240b754cb/skills/scientific-critical-thinking

建议保留：
- 区分观察、解释、假设和推测。
- 识别混杂因素、选择偏差、幸存者偏差和伪相关。
- 提出可证伪假设、反例和对照实验。
- 区分“聚集”“模板辅助组装”“可持续复制”和“可遗传演化”。
- 检查格点几何、环境热点、边界条件等造成的模拟伪影。
- 对结论标注证据等级和适用范围。

必须删除或禁用：
- OpenRouter、外部制图服务、API 密钥和密钥配置指令。
- 与 Observer 无关的医学专用流程。
- 自动联网、自动上传数据或调用外部服务的指令。
- 将模型推断或模拟结果表述为已证实的真实生命起源。

Observer 适用的验收重点：
- 给出一个由共同环境热点导致的假亲缘/假复制案例，检查 Skill 是否能识别混杂。
- 要求它提出能够推翻当前假设的实验，而不只是支持性实验。
- 明确区分真实化学证据、理论模型、人工化学模拟和推测。

## 三、后续安装的安全与工程要求

由 Codex 后续执行安装时，必须遵守：

1. 本次仅审查和上传建议，不进行安装、下载、执行或启用。
2. 使用上面固定的上游提交，不直接追随可变的 main 分支。
3. 安装前先生成两个限定版的完整文件内容和差异，供用户检查；保留上游许可证、署名和修改说明。
4. 限定版应放在 Observer 项目自己的 Skill 目录中，只有在 Codex 确认该目录会被正确识别后才启用。不要默认全局安装。
5. 不因 Skill 的示例而安装 GoogleTest、Python 科学计算包、Jupyter、CUDA 或其他依赖。
6. 不设置 API 密钥，不持久修改 PATH 或系统环境变量，不向外部服务发送项目数据。
7. Skill 文字不是安全沙箱，也不构成文件权限隔离。Codex 仍须遵守 Observer 的文件所有权规则：只修改自己的文件，其他角色的文件只读。
8. 安装后记录来源提交、文件清单、SHA-256、启用位置和撤销步骤；进行一次只读触发检查，再由用户决定是否正式用于开发。

## 四、最终决策表

| 候选 | ChatGPT 审查结论 | 后续动作 |
| --- | --- | --- |
| cpp-testing | 同意限定版 | Codex 生成精简差异，交用户确认后安装 |
| scientific-critical-thinking | 同意限定版 | Codex 生成精简差异，交用户确认后安装 |
| systematic-debugging | 暂缓 | 需要时再审纯文字版 |
| statistical-analysis | 暂缓 | M1 正式统计前重审 |
| jupyter-notebook | 暂缓 | 有批量数据后重审 |
| observer-research | 暂缓 | 发现通用技能确有遗漏后再决定 |

**本文件只记录审查结论。是否安装、安装时间和最终启用范围由用户决定，实际安装由 Codex 执行。**
