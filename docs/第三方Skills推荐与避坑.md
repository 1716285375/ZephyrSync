# 第三方 Skills 推荐与避坑

## 结论

ZephyrSync 的核心业务技能建议自建，因为它强绑定你的项目边界：Linux/WSL2、C++20、POSIX UDP、权威服务器、状态同步、AOI、延迟补偿。第三方技能更适合补充通用流程，不建议替代核心项目技能。

## 推荐优先级

### 1. 官方 / 内置技能优先

优先使用 Claude Code 内置或官方技能：

- `/debug`：调试失败、崩溃、测试不通过。
- `/code-review`：代码审查。
- `/run`：启动应用并观察运行结果。
- `/verify`：构建运行并验证改动。
- `/batch`：批量修改。
- `/loop`：迭代式修复。
- 官方 `skill-creator`：创建、优化、验证自定义 skill。

适合 ZephyrSync 的用法：让官方通用技能负责“流程”，让本包的项目专用技能负责“项目规则”。

### 2. 可考虑第三方 marketplace / skill library

可考虑但要审查后再用：

- daymade/claude-code-skills：偏 Claude Code 工作流、文档处理、技能创建、故障排查。
- anthropics/skills：官方公开 Agent Skills 仓库，可参考结构和官方 skill-creator。
- ComposioHQ/awesome-claude-skills：用于发现技能，不建议盲装。
- alirezarezvani/claude-skills：数量很多，适合挑选通用工程、文档、脚本类技能，但必须逐个审查。

## ZephyrSync 可直接复用的第三方方向

建议找这些通用技能，而不是找“游戏同步”技能：

| 方向 | 是否值得用第三方 | 原因 |
|---|---:|---|
| skill-creator | 高 | 官方/成熟方案，避免自己摸索 skill 结构 |
| code review | 高 | 通用代码审查流程可复用 |
| debug workflow | 高 | 调试流程通用，但需叠加本项目技能 |
| cmake helper | 中 | 可参考，但要防止引入 Windows/MSVC 默认路径 |
| docs / markdown cleanup | 中 | 对 README、开发文档有用 |
| mermaid diagram | 中 | 对架构图有用 |
| security scan / secret scan | 中 | 对第三方 skill 和脚本审查有用 |
| C++ style | 低 | 你的项目规范更具体，自建更稳 |
| network programming | 低 | 第三方可能偏 TCP/HTTP/asio，不一定符合 ZephyrSync |
| Unity networking | 低 | 第三方可能默认 NGO/Mirror，不符合本项目自研 UDP SDK |
| game server framework | 低 | 容易把项目带偏到完整 MMO/Actor/数据库 |

## 安全原则

第三方 Skill 可能包含脚本、引用文件和执行步骤。安装前要：

1. 打开 `SKILL.md` 读完。
2. 检查是否有 `scripts/`。
3. 搜索危险命令：`rm -rf`、`curl | bash`、`sudo`、`chmod 777`、上传密钥、读取全盘文件等。
4. 不要把第三方 skill 放进自动加载的 Always Loaded 区域。
5. 不要让第三方 skill 修改 `.claude/skills` 自身，除非你正在明确维护 skill。
6. 优先使用只读参考型 skill，谨慎使用自动执行脚本型 skill。
7. 对 marketplace 技能固定版本或 commit，避免行为漂移。

## 推荐组合

### 开发 ZephyrSync 核心代码

```text
自建：zephyr-project-guard
自建：linux-wsl2-cmake-vcpkg
自建：cpp20-code-style
自建：对应模块 skill
官方：/code-review 或 /debug
```

### 写 README / 架构图 / 演示文档

```text
自建：zephyr-project-guard
自建：interview-resume 或 project-overview context
第三方：docs-cleaner / mermaid-tools / markdown-cleanup 类技能
```

### 创建或优化更多技能

```text
官方或成熟第三方：skill-creator
自建：context-switcher-skill-router
```

## 不建议

- 不建议安装“一键全栈项目生成器”类 skill。
- 不建议安装默认引入数据库、认证、支付、前端 UI 的 skill。
- 不建议让第三方 skill 自动重写项目 CMake、CLAUDE.md 或脚本。
- 不建议把几十个 skill 全部 Always Load。

ZephyrSync 的策略应该是：核心规则自建，通用流程复用，第三方只做辅助。
