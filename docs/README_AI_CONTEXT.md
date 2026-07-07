# ZephyrSync AI 上下文切换系统

这套文件用于给 ZephyrSync 项目配置 **Claude Code / AI 编程助手上下文**。它会根据当前 Git 分支和你的问题关键词，自动把最相关的项目文档导入 `CLAUDE.md`，减少 AI 每次回答时跑偏、忘记架构边界或把项目误讲成普通后端项目。

## 1. 适配项目

项目：**ZephyrSync**  
定位：**C++20 权威服务器状态同步与延迟补偿框架**  
环境：**Linux / WSL2**  
核心链路：

```text
POSIX UDP Transport
→ PacketHeader / InputBundle / Snapshot
→ 60Hz 权威 Tick 模拟
→ Unity C# SDK 本地预测与远端插值
→ Delta Snapshot / AOI / Bandwidth Budget
→ Lag Compensation
→ Headless Bot / CSV Metrics / Benchmark Report
```

## 2. 放置位置

推荐直接把本包内容复制到项目根目录：

```text
ZephyrSync/
├─ CLAUDE.md
├─ context-switcher.sh
├─ context/
│  ├─ project-overview.md
│  ├─ linux-wsl2-dev.md
│  ├─ transport-posix-udp.md
│  ├─ protocol-network.md
│  ├─ simulation-authoritative.md
│  ├─ replication-delta-aoi.md
│  ├─ unity-csharp-sdk.md
│  ├─ lag-compensation-combat.md
│  ├─ testing-benchmark.md
│  ├─ roadmap-milestones.md
│  ├─ interview-resume.md
│  └─ debugging-hotfix.md
└─ examples/
   └─ git-hooks/
      └─ post-checkout
```

## 3. 初始化

```bash
cd ~/zz/cpp/project/ZephyrSync
chmod +x context-switcher.sh
./context-switcher.sh "初始化 ZephyrSync 项目上下文"
```

执行后，`CLAUDE.md` 会出现一个自动生成块：

```md
<!-- ZEPHYRSYNC_CONTEXT_BEGIN -->
@./context/project-overview.md
@./context/linux-wsl2-dev.md
...
<!-- ZEPHYRSYNC_CONTEXT_END -->
```

你可以在自动块以外继续写自己的长期偏好，例如代码风格、回答格式、当前里程碑等。脚本不会删除自动块外的手写内容。

## 4. 日常使用

### 4.1 根据问题切换上下文

```bash
./context-switcher.sh "我要实现 POSIX UDP socket、ACK 和 RTT"
./context-switcher.sh "Delta Snapshot 和 AOI 带宽预算怎么写"
./context-switcher.sh "Unity 客户端预测校正怎么接入"
./context-switcher.sh "延迟补偿命中回溯怎么实现"
```

### 4.2 根据分支自动加载上下文

脚本会读取当前 Git 分支：

| 分支示例 | 自动加载 |
|---|---|
| `feature/transport-posix` | Transport、Protocol、Testing |
| `feature/protocol-codec` | Protocol、Testing |
| `feature/simulation-loop` | Simulation、Protocol |
| `feature/replication-delta` | Replication、Protocol、Testing |
| `feature/aoi-grid` | Replication/AOI、Testing |
| `feature/unity-sdk` | Unity SDK、Protocol、Simulation |
| `feature/lag-compensation` | Lag Compensation、Simulation、Testing |
| `feature/bot-benchmark` | Testing、Replication/AOI |
| `hotfix/*` | Debugging、Testing |

### 4.3 预览但不写入

```bash
./context-switcher.sh --dry-run "UDP 丢包重传"
```

### 4.4 清理自动块

```bash
./context-switcher.sh --clean
```

## 5. 推荐工作流

### 5.1 开始一个模块前

```bash
git checkout -b feature/transport-posix
./context-switcher.sh "准备实现非阻塞 UDP、包序列号、ACK、RTT"
```

然后再打开 Claude Code / AI 编程助手，让它读取当前 `CLAUDE.md`。

### 5.2 提问方式

建议这样问：

```text
基于当前 CLAUDE.md 上下文，帮我实现 core/transport/udp_socket.hpp 和 udp_socket.cpp。
要求 Linux/WSL2、POSIX socket、非阻塞、poll 轮询、错误处理不要抛异常。
```

不要这样问：

```text
帮我写一个网络库。
```

ZephyrSync 的上下文很明确，提问时要把模块、约束和验收标准讲清楚。

## 6. 可选 Git Hook

把示例 hook 复制到 `.git/hooks/post-checkout` 后，每次切换分支会自动刷新 `CLAUDE.md`：

```bash
cp examples/git-hooks/post-checkout .git/hooks/post-checkout
chmod +x .git/hooks/post-checkout
```

## 7. 设计原则

1. `CLAUDE.md` 保留项目长期规则。
2. `context/*.md` 拆成小文档，按模块导入。
3. `context-switcher.sh` 只维护自动块，不改手写内容。
4. AI 不应该替你改变项目主线：先权威输入闭环，再全量快照，再 Unity，再预测校正，再 Delta/AOI，再压测和延迟补偿。
5. 不要让 AI 把 ZephyrSync 写成通用网关、业务后端、数据库项目或完整 MMO 引擎。
