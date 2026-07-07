# ZephyrSync AI 上下文切换系统｜使用文档

## 1. 这是什么

这是给 ZephyrSync 项目准备的一套 AI 编程助手上下文管理方案。它参考了你给出的 `context-switcher.sh` 思路，但做了三点项目化改造：

1. **从通用 Web 项目改成 ZephyrSync 专用**：分支和关键词围绕 POSIX UDP、协议、权威模拟、Unity SDK、Delta Snapshot、AOI、延迟补偿、Bot 压测等模块设计。
2. **适配 Linux / WSL2 开发环境**：默认路径、构建命令、抓包、ASan、POSIX socket 都按你的 Linux 环境组织。
3. **避免上下文越堆越多**：不是简单向 `CLAUDE.md` 追加，而是维护一个自动生成块；切换分支时会刷新上下文，不会留下过期导入。

## 2. 文件结构

```text
zephyrsync_ai_context_pack/
├─ CLAUDE.md
├─ context-switcher.sh
├─ README.md
├─ ZephyrSync_AI上下文切换系统_使用文档.md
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

## 3. 安装方式

把压缩包解压后，将里面的文件复制到你的项目根目录：

```bash
cd ~/zz/cpp/project/ZephyrSync
cp -r /path/to/zephyrsync_ai_context_pack/* .
chmod +x context-switcher.sh
```

初始化：

```bash
./context-switcher.sh "初始化 ZephyrSync 项目上下文"
```

## 4. 使用示例

### 4.1 开发 UDP 传输层

```bash
git checkout -b feature/transport-posix
./context-switcher.sh "实现 POSIX UDP socket、ACK、RTT、非阻塞 poll"
```

会自动导入：

```text
project-overview.md
linux-wsl2-dev.md
transport-posix-udp.md
protocol-network.md
testing-benchmark.md
```

### 4.2 开发协议层

```bash
git checkout -b feature/protocol-codec
./context-switcher.sh "实现 PacketHeader、InputBundle、Snapshot 编解码"
```

会自动导入：

```text
project-overview.md
linux-wsl2-dev.md
protocol-network.md
testing-benchmark.md
```

### 4.3 开发 Unity SDK

```bash
git checkout -b feature/unity-sdk
./context-switcher.sh "Unity C# SDK 本地预测、服务端校正和远端插值"
```

会自动导入：

```text
project-overview.md
linux-wsl2-dev.md
unity-csharp-sdk.md
protocol-network.md
simulation-authoritative.md
```

### 4.4 开发 AOI / Delta Snapshot

```bash
git checkout -b feature/replication-delta-aoi
./context-switcher.sh "Delta Snapshot、Baseline、AOI、带宽预算"
```

会自动导入：

```text
project-overview.md
linux-wsl2-dev.md
replication-delta-aoi.md
protocol-network.md
testing-benchmark.md
```

## 5. 推荐和 AI 配合的提问模板

```text
基于当前 CLAUDE.md 上下文，帮我实现 <文件路径>。
当前模块是 <模块名>。
要求：
1. Linux / WSL2；
2. C++20；
3. 不使用 Windows 专属 API；
4. 给出 CMake 接入方式；
5. 给出 GTest 单元测试；
6. 给出构建和测试命令。
```

示例：

```text
基于当前 CLAUDE.md 上下文，帮我实现 core/transport/udp_socket.hpp 和 core/transport/udp_socket.cpp。
当前模块是 Transport。
要求 Linux / WSL2、C++20、POSIX socket、非阻塞、poll 轮询、错误处理不要抛异常，并给出 GTest。
```

## 6. 可选 Git Hook

安装后，每次切换分支自动刷新上下文：

```bash
cp examples/git-hooks/post-checkout .git/hooks/post-checkout
chmod +x .git/hooks/post-checkout
```

## 7. 为什么这样设计

原始脚本是“向 CLAUDE.md 追加上下文”，适合简单项目。但 ZephyrSync 是多模块工程，分支经常切换，如果只追加会出现：

- 开发 `feature/aoi` 时还残留 `feature/unity` 上下文；
- CLAUDE.md 越来越长；
- AI 把多个阶段混在一起；
- 还没到 M5/M6 就开始建议复杂 Delta、可靠 UDP、分布式架构。

所以这里改成自动块：

```md
<!-- ZEPHYRSYNC_CONTEXT_BEGIN -->
...
<!-- ZEPHYRSYNC_CONTEXT_END -->
```

脚本每次只刷新这个块，保留你在块外写的长期规则。

## 8. 核心原则

- 先跑通权威输入闭环，再优化协议。
- 先全量快照，再做 Delta。
- 先 C++ 客户端闭环，再接 Unity。
- 先单线程正确，再用指标决定是否多线程。
- 先 Uniform Grid AOI，再考虑更复杂空间索引。
- 客户端只提交输入和意图，权威状态永远由服务端决定。
- 简历只能写真实实现和真实压测数据。
