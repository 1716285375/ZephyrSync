---
title: ZephyrSync 完整项目开发文档
version: 1.3
status: Ready for Development / Job-Oriented Optimized
date: 2026-07-06
platform: Linux / WSL2
language: C++20 / C#
---

# ZephyrSync 完整项目开发文档（岗位对标优化版）

> **项目名称**：ZephyrSync  
> **项目定位**：C++20 权威服务器状态同步与延迟补偿框架  
> **主要测试客户端**：Unity 2D Space Shooter、Unity Boss Room Slice  
> **首发开发平台**：Linux / WSL2（当前环境：Linux 6.6.87.2-microsoft-standard-WSL2，x86_64）  
> **命名说明**：Zephyr 表示“轻风”，用于强调低延迟、轻量传输、平滑同步与弱网下的状态稳定性；Sync 对应权威状态复制、预测校正和延迟补偿。  

---

## 0. 文档用途

## 0.1 本次优化重点

本版文档不继续堆功能，而是把 ZephyrSync 明确收束成一个**游戏服务端求职项目**。核心目标是让项目能回答游戏服务端岗位最常见的深挖问题：

- 为什么选择权威服务器 + 状态同步，而不是帧同步；
- 输入、快照、预测、校正、插值之间的完整链路是什么；
- AOI 为什么能降低带宽和 CPU，复杂度如何表达；
- 延迟补偿到底回溯什么，客户端能不能伪造命中；
- 单线程 MVP 如何自然演进到网关服、逻辑服、场景服和战斗服；
- 项目指标如何实测，而不是只写“优化了性能”。

本项目不以“改造某个 GitHub 游戏服务器”为主线。开源项目只用于对标架构、补齐工程细节和学习 README 表达方式，不作为简历项目的主体来源。

---

## 0.2 项目一句话主线

> ZephyrSync 不是通用后端中间件，也不是完整 MMO 引擎，而是一个面向动作/射击类游戏的 C++20 权威战斗同步框架，用可运行 Demo 和压测数据证明状态同步、AOI、预测校正与延迟补偿能力。

这句话必须贯穿 README、简历和面试讲述，避免把它讲成“又一个网络库”或“简化版 KBEngine”。

---

本文档是 ZephyrSync 第一阶段开发的统一依据，用于约束：

- 项目范围和技术边界；
- Linux / WSL2 开发环境；
- 服务端、协议、Unity SDK 和压测工具的结构；
- 网络包格式与同步流程；
- 开发顺序、测试方法和验收标准；
- 依赖策略、风险控制和最终展示内容。

开发过程中，如果代码实现与本文档冲突，应先更新文档中的设计决策，再修改实现，避免协议、服务端和 Unity 客户端各自演化。

---

# 1. 项目概述

## 1.1 一句话定位

ZephyrSync 是一个面向多人动作、射击与小规模在线战斗游戏的 C++20 权威服务器状态同步框架，重点实现输入驱动模拟、状态复制、客户端预测校正、AOI 兴趣管理、带宽预算与命中回溯，并通过 Unity 2D Space Shooter、Unity Boss Room Slice 和 C++ Headless Bot 验证其可用性。

## 1.2 项目价值

本项目用于展示以下能力：

- 现代 C++ 工程组织与跨模块接口设计；
- UDP、序列号、ACK、重传、RTT 等网络基础；
- 固定 Tick 权威模拟；
- 高频状态序列化、量化和增量快照；
- 客户端预测、服务端校正和远端插值；
- AOI 兴趣管理和带宽调度；
- 射击命中回溯和延迟补偿；
- Unity C# 与 C++ 服务端的跨语言协议对接；
- 自动化测试、压测、指标采集和性能分析。

## 1.3 项目目标

第一版需要形成一个可运行、可测试、可演示、可复现的完整闭环：

```text
Unity 客户端采集输入
        ↓
UDP 发送 InputBundle
        ↓
C++ 服务端固定 Tick 权威模拟
        ↓
为每个客户端执行 AOI 与状态复制
        ↓
发送 Snapshot
        ↓
Unity 本地预测校正 + 远端插值
        ↓
Headless Bot 执行并发和弱网测试
        ↓
导出 CSV 指标与对比图
```

## 1.4 非目标

第一版不实现：

- 登录、支付、公会、好友、商城等业务系统；
- 大型 MMO 分区、跨服和全球部署；
- 商用级 NAT 穿透、Relay 和全球网络加速；
- 完整反作弊系统；
- 完整 ECS 游戏引擎；
- 复杂物理引擎同步；
- 语音、文本聊天和社交系统；
- 数据库存档；
- 商用级加密认证体系。

---

## 1.5 面向游戏服务端岗位的能力映射

ZephyrSync 的定位要直接对齐游戏服务端 JD，而不是泛泛展示“会写 C++”。

| 岗位高频要求 | ZephyrSync 对应模块 | 必须能讲清楚的问题 |
|---|---|---|
| 网络协议设计 | PacketHeader、MessageFrame、ACK、可靠/不可靠通道 | 为什么高频状态不用 Protobuf，为什么包长控制在 1200 bytes |
| 帧同步/状态同步 | 权威 Tick、InputBundle、Snapshot、Delta | 为什么本项目选择状态同步，适合什么游戏，不适合什么游戏 |
| 客户端预测 | Input History、Reconcile、Replay | 为什么本地移动立即响应，服务端校正如何避免抖动 |
| AOI | Uniform Grid、Enter/Stay/Leave、带宽预算 | 如何从全量广播变为兴趣过滤，复杂度怎么表达 |
| 战斗服务器 | FireCommand、CombatSystem、Lag Compensation | 客户端为什么不能提交命中，服务端如何回溯判定 |
| 弱网处理 | RTT、Jitter、Loss、Snapshot Buffer | 100ms/200ms 延迟下玩家看到什么，系统如何收敛 |
| 防作弊基础 | 输入校验、频率限制、服务端权威状态 | 客户端能伪造什么，服务端如何拒绝 |
| 性能优化 | 量化、Delta、对象复用、CSV 指标 | 优化前后数据怎么测，P95/P99 怎么解释 |

简历中只写做完并测过的点，未完成内容放 README Roadmap，不写进项目成果。

## 1.6 项目叙事边界

不要把 ZephyrSync 和存储引擎、通用后端、中间件项目混成一个故事。

正确叙事：

```text
ZephyrSync：游戏服务端方向
关键词：权威服务器、状态同步、AOI、预测校正、延迟补偿、弱网压测

LSM-Tree / 存储引擎：通用后端/基础软件方向
关键词：索引结构、WAL、Compaction、缓存、读写放大、持久化
```

如果投递游戏服务端岗位，ZephyrSync 放在更靠前位置；如果投递通用 C++ 后端，存储引擎可以放在更靠前位置。两个项目可以互补，但不要强行合并成同一个技术主线。

---

# 2. 已确定的核心技术决策

## 2.1 开发环境

| 项目 | 决策 |
|---|---|
| 操作系统 | Linux / WSL2，当前环境为 `Linux Zz 6.6.87.2-microsoft-standard-WSL2 x86_64` |
| 推荐发行版 | Ubuntu 22.04 / 24.04 LTS；WSL2 下优先使用 Ubuntu |
| C++ 编译器 | GCC 13+ 或 Clang 18+ |
| C++ 标准 | C++20 |
| 架构 | x86_64 |
| 构建系统 | CMake 3.28+ |
| 构建生成器 | Ninja |
| 依赖管理 | vcpkg Manifest Mode，Triplet 使用 `x64-linux` |
| 调试工具 | GDB / LLDB、Valgrind、AddressSanitizer、UndefinedBehaviorSanitizer |
| 网络分析 | tcpdump / Wireshark / tshark |
| Unity | Unity 6 LTS；服务端在 Linux/WSL2，Unity 客户端可在 Windows Editor 或 Linux Editor 运行 |
| Unity 网络实现 | 纯 C# UDP SDK |
| C++ 与 Unity 连接 | UDP 网络协议，不使用 `.dll` / `.so` 原生插件 |
| 高频序列化 | 自定义 ByteWriter / BitWriter |
| Protobuf | MVP 不使用 |
| GameNetworkingSockets | 可选后端，默认关闭 |
| 服务端线程模型 | MVP 单模拟线程 + 非阻塞 UDP |
| 测试游戏 | Unity 2D Space Shooter 为主，Boss Room Slice 为二期 |

### WSL2 开发边界

ZephyrSync 的服务端、Bot、Benchmark、单元测试和压测脚本默认在 WSL2 Linux 内完成。Unity 画面端可以继续放在 Windows 宿主机中运行，通过 UDP 连接 WSL2 服务端。

推荐原则：

- C++ 服务端全部在 Linux 文件系统内开发，例如 `~/zz/cpp/project/ZephyrSync`；
- 不把源码放在 `/mnt/c/...` 下长期编译，避免 WSL 跨文件系统 I/O 变慢；
- 服务端默认监听 `0.0.0.0:27020`，本机 Unity 可优先连接 `127.0.0.1:27020`；
- 如果 Windows Unity 无法直连，再用 `ip addr show eth0` 查看 WSL2 IP；
- Linux 防火墙、Windows 防火墙、杀毒软件都可能影响 UDP 测试；
- 性能报告必须注明是在 WSL2 还是原生 Linux 下测试，最终简历数据建议优先使用原生 Linux 或同一台机器的稳定环境复测。

## 2.2 为什么 MVP 不使用 Protobuf

高频同步数据需要精确控制：

- 每个字段占用的位数；
- 位置、速度和旋转的量化方式；
- Delta 字段变更掩码；
- 单包大小和 MTU；
- 编解码过程中的内存分配。

因此，MVP 使用自定义二进制协议。Protobuf 只可能在未来用于低频业务消息，不进入核心同步链路。

## 2.3 为什么 Unity 不调用 C++ 动态库

Unity 客户端与服务端通过 UDP 通信，可以避免：

- Windows `.dll`、Linux `.so`、macOS `.dylib` 的平台差异；
- Mono 与 IL2CPP 插件差异；
- C++ ABI 和 C# P/Invoke 封送问题；
- OpenSSL、Protobuf、GameNetworkingSockets 等传递依赖导致的加载失败；
- Editor 可用但打包后在另一平台加载失败。

C++ 与 C# 只共享协议规范和测试向量，不共享二进制对象和内存。这样服务端可以稳定运行在 Linux/WSL2，Unity 只负责输入、表现、预测和插值。

## 2.4 为什么 GameNetworkingSockets 默认关闭

GameNetworkingSockets 是可选的成熟传输后端，但它会引入更多构建依赖。核心项目必须在不安装该库时仍可完整构建和运行。

```text
默认：UdpLiteTransport
可选：GameNetworkingSocketsTransport
```

## 2.5 为什么先做单线程服务器

第一版的重点是同步正确性，不是提前进行复杂并发设计。单线程模型具有以下优势：

- Tick 执行顺序明确；
- 不需要为世界状态增加大量锁；
- 网络问题和模拟问题更容易复现；
- 可通过真实指标判断是否需要并行化。

在性能报告证明单线程成为瓶颈后，再拆分网络接收、编码或 AOI 任务。

## 2.6 为什么不直接改 KBEngine / skynet / NoahGameFrame

开源游戏服务器框架适合读，不适合作为本项目主体。

原因：

1. 知名项目面试官可能见过，直接改造很容易被追问到原项目架构细节；
2. 改别人的模块不等于理解权威同步、AOI、回溯和预测校正；
3. ZephyrSync 的优势是链路小而完整，能从输入、模拟、复制、AOI、弱网到指标全部讲清楚；
4. 求职项目最重要的不是“功能很多”，而是“每个关键设计都有自己的理由和实测数据”。

本项目允许参考开源框架的模块边界、目录命名、架构图和 README 表达方式，但不复制其核心代码。

## 2.7 开源项目参考边界

| 项目 | 适合参考 | 不适合照搬 |
|---|---|---|
| KBEngine | MMO 引擎模块划分、实体概念、客户端接入思路 | 直接改造成简历项目主体 |
| NoahGameFrame | C++ 游戏服务器分层、插件化组织 | 把插件系统作为 MVP 主线 |
| skynet | Actor/服务模型、消息驱动、分布式思路 | 语言栈和 C++ 简历主线不一致 |
| GameNetworkingSockets | 可靠 UDP、网络统计、弱网模拟 | 取代本项目的状态复制和 AOI 设计 |
| Unity Boss Room | 战斗房间、技能表现、多人样例资源 | 迁移 Lobby、Relay、Authentication 全链路 |

使用原则：

```text
开源项目用于对标和查漏
ZephyrSync 保持原创实现和可解释设计
性能数据来自自己压测
简历只写自己实现和验证过的部分
```


---

# 3. 总体架构

```text
┌──────────────────────── ZephyrSync Server ───────────────────────┐
│                                                                 │
│  Platform        Transport         Protocol                     │
│  ├ Clock         ├ UDP Socket      ├ PacketHeader               │
│  ├ Endian        ├ Connection      ├ MessageFrame               │
│  ├ Logging       ├ ACK/RTT         ├ ByteReader/Writer          │
│  └ Error         ├ Reliable Msg    └ BitReader/Writer           │
│                  └ Impairment                                   │
│                                                                 │
│  Simulation      Replication       AOI                          │
│  ├ Fixed Tick    ├ Snapshot        ├ Uniform Grid               │
│  ├ Input Queue   ├ Baseline        ├ Enter/Stay/Leave           │
│  ├ Movement      ├ Delta           ├ Hysteresis                 │
│  ├ Projectile    ├ Quantization    └ Priority                   │
│  └ Combat        └ Budget                                       │
│                                                                 │
│  Lag Compensation               Metrics & Testing               │
│  ├ History Ring Buffer           ├ CSV Metrics                  │
│  ├ Tick Mapping                  ├ Packet Trace                 │
│  ├ Historical Interpolation      ├ Replay                       │
│  └ Authoritative Hit Test        └ Benchmark                    │
└──────────────────────────┬──────────────────────────────────────┘
                           │ UDP
          ┌────────────────┼─────────────────┐
          ▼                ▼                 ▼
 Unity Space Shooter   Boss Room Slice   C++ Headless Bot
   C# SDK                 C# SDK             C++ SDK
```

## 3.1 运行进程

MVP 包含以下可执行程序：

```text
zephyr_server        权威服务器
zephyr_test_client   C++ 协议测试客户端
zephyr_bot           多虚拟客户端压测工具
zephyr_packet_dump   离线数据包解析工具，可后置
```

Linux 下默认输出路径：

```text
out/build/linux-gcc-debug/apps/zephyr_server/zephyr_server
out/build/linux-gcc-debug/apps/zephyr_test_client/zephyr_test_client
out/build/linux-gcc-debug/apps/zephyr_bot/zephyr_bot
```

Unity 工程是独立项目，通过 C# SDK 连接 `zephyr_server`。如果 Unity 在 Windows 宿主机中运行，服务端建议监听 `0.0.0.0`，客户端优先尝试 `127.0.0.1`，失败时再使用 WSL2 的 `eth0` 地址。

## 3.2 数据流

```text
客户端：
Input → Local Prediction → Input History → InputBundle → UDP

服务端：
UDP → Packet Validation → Connection → Input Queue
    → Fixed Tick Simulation
    → AOI → Replication → Snapshot → UDP

客户端：
UDP → Snapshot Decode
    ├ Local Player：Reconcile + Replay
    └ Remote Player：Snapshot Buffer + Interpolation
```

## 3.3 单进程 MVP 与真实游戏服务端架构的映射

ZephyrSync 第一版是单进程服务器，但文档和代码边界要能自然映射到真实游戏服务端架构。

```text
真实线上架构：
Client
  ↓
Gateway / 接入服
  ↓
Logic / 房间服
  ↓
Scene / 战斗服
  ↓
Metrics / Replay / Log

ZephyrSync MVP：
Client
  ↓
Transport + Connection
  ↓
ServerLoop + World
  ↓
Simulation + Replication + AOI + LagComp
  ↓
Metrics + Trace
```

MVP 不拆进程，但模块边界必须按未来拆分设计：

| 未来服务 | MVP 对应模块 | 当前实现原则 |
|---|---|---|
| 网关服 Gateway | Transport、Connection、Packet Validation | 负责连接、包校验、ACK、限频 |
| 房间/逻辑服 Logic | Session、PlayerInputState、Reliable Event | 负责玩家生命周期和稳定事件 |
| 场景/战斗服 Scene/Battle | World、Simulation、Combat、LagComp | 负责权威 Tick 和战斗判定 |
| 观测与日志服务 | Metrics、Trace、Replay | 负责测试报告、故障回放和指标导出 |

面试时不要说“我做了分布式游戏服务器”，而是说：

> 第一版为了保证同步正确性采用单进程固定 Tick；代码层面按网关、连接、模拟、复制、AOI、指标边界拆分，后续可以将网络接入、战斗房间和指标采集拆成独立进程。

---


---

# 4. 推荐仓库结构

```text
ZephyrSync/
├─ CMakeLists.txt
├─ CMakePresets.json
├─ vcpkg.json
├─ LICENSE
├─ README.md
├─ .clang-format
├─ .editorconfig
├─ .gitignore
│
├─ cmake/
│  ├─ ZephyrCompilerOptions.cmake
│  ├─ ZephyrWarnings.cmake
│  └─ ZephyrSanitizers.cmake
│
├─ core/
│  ├─ CMakeLists.txt
│  ├─ base/
│  │  ├─ types.hpp
│  │  ├─ result.hpp
│  │  ├─ clock.hpp
│  │  └─ sequence.hpp
│  ├─ platform/
│  │  ├─ platform_config.hpp
│  │  └─ linux/
│  │     ├─ socket_runtime.hpp
│  │     ├─ socket_runtime.cpp
│  │     ├─ socket_error.hpp
│  │     └─ socket_error.cpp
│  ├─ transport/
│  │  ├─ endpoint.hpp
│  │  ├─ transport_event.hpp
│  │  ├─ i_transport.hpp
│  │  ├─ udp_socket.hpp
│  │  ├─ udp_socket.cpp
│  │  ├─ udp_lite_transport.hpp
│  │  ├─ udp_lite_transport.cpp
│  │  ├─ connection.hpp
│  │  ├─ ack_tracker.hpp
│  │  ├─ reliable_channel.hpp
│  │  └─ network_impairment.hpp
│  ├─ protocol/
│  │  ├─ protocol_constants.hpp
│  │  ├─ message_type.hpp
│  │  ├─ packet_header.hpp
│  │  ├─ byte_writer.hpp
│  │  ├─ byte_reader.hpp
│  │  ├─ bit_writer.hpp
│  │  ├─ bit_reader.hpp
│  │  ├─ packet_encoder.hpp
│  │  └─ packet_decoder.hpp
│  ├─ simulation/
│  │  ├─ server_loop.hpp
│  │  ├─ world.hpp
│  │  ├─ entity.hpp
│  │  ├─ input_command.hpp
│  │  ├─ input_buffer.hpp
│  │  ├─ movement_system.hpp
│  │  ├─ projectile_system.hpp
│  │  └─ combat_system.hpp
│  ├─ replication/
│  │  ├─ entity_state.hpp
│  │  ├─ snapshot.hpp
│  │  ├─ snapshot_history.hpp
│  │  ├─ delta_codec.hpp
│  │  ├─ quantization.hpp
│  │  ├─ replication_context.hpp
│  │  └─ replication_scheduler.hpp
│  ├─ aoi/
│  │  ├─ uniform_grid.hpp
│  │  ├─ interest_set.hpp
│  │  └─ interest_manager.hpp
│  ├─ lag_compensation/
│  │  ├─ historical_state.hpp
│  │  ├─ history_buffer.hpp
│  │  ├─ tick_mapper.hpp
│  │  └─ lag_compensator.hpp
│  └─ metrics/
│     ├─ metric_sample.hpp
│     ├─ metrics_registry.hpp
│     ├─ csv_exporter.hpp
│     └─ trace_writer.hpp
│
├─ sdk/
│  ├─ cpp/
│  │  ├─ zephyr_client.hpp
│  │  └─ zephyr_client.cpp
│  └─ csharp/
│     └─ com.jiezcode.zephyrsync/
│        ├─ package.json
│        └─ Runtime/
│           ├─ Transport/
│           ├─ Protocol/
│           ├─ Prediction/
│           ├─ Interpolation/
│           └─ UnityIntegration/
│
├─ apps/
│  ├─ zephyr_server/
│  ├─ zephyr_test_client/
│  ├─ zephyr_bot/
│  └─ zephyr_packet_dump/
│
├─ tests/
│  ├─ unit/
│  ├─ integration/
│  ├─ protocol_vectors/
│  └─ weak_network/
│
├─ benchmarks/
│  ├─ protocol_benchmark.cpp
│  ├─ snapshot_benchmark.cpp
│  └─ aoi_benchmark.cpp
│
├─ tools/
│  ├─ run_local_demo.sh
│  ├─ run_benchmark.sh
│  ├─ run_weaknet_matrix.sh
│  ├─ generate_report.py
│  └─ wireshark/
│
├─ examples/
│  ├─ unity_space_shooter/
│  └─ boss_room_slice/
│
└─ docs/
   ├─ architecture.md
   ├─ linux_setup.md
   ├─ protocol.md
   ├─ replication.md
   ├─ unity_integration.md
   ├─ testing.md
   └─ benchmark_report.md
```

### 目录设计原则

- `core/` 不依赖 Unity，也不依赖任何 Windows 专有 API；
- Linux Socket 细节只允许出现在 `core/platform/linux/` 和 `core/transport/udp_socket.cpp`；
- `apps/` 只组合模块，不堆业务逻辑；
- `tools/*.sh` 是 Linux/WSL2 一键脚本，Windows 脚本不进入 MVP；
- Unity C# SDK 只根据协议文档实现，不直接引用 C++ 头文件。

# 5. Linux / WSL2 开发环境

## 5.1 当前环境确认

你当前给出的环境是：

```bash
(base) jie@Zz:~/zz/cpp/project/ZephyrSync$ uname -a
Linux Zz 6.6.87.2-microsoft-standard-WSL2 #1 SMP PREEMPT_DYNAMIC Thu Jun 5 18:30:46 UTC 2025 x86_64 x86_64 x86_64 GNU/Linux
```

这说明项目当前运行在 **WSL2 Linux 内核 + x86_64 架构** 下。ZephyrSync 的 C++ 服务端、Bot、Benchmark 和测试全部按 Linux 原生工具链组织。

## 5.2 必装软件

### 基础构建工具

Ubuntu / WSL2 推荐安装：

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  gcc g++ \
  clang lldb gdb \
  cmake ninja-build \
  git git-lfs \
  pkg-config \
  curl zip unzip tar \
  python3 python3-pip python3-venv
```

版本检查：

```bash
gcc --version
g++ --version
clang++ --version
cmake --version
ninja --version
git --version
python3 --version
```

推荐版本：

| 工具 | 推荐 |
|---|---|
| GCC | 13+ |
| Clang | 18+ |
| CMake | 3.28+ |
| Ninja | 1.11+ |
| Python | 3.11+ |

Ubuntu 官方源的 CMake 版本可能偏旧。如果低于 3.28，优先使用 Kitware APT 源、Snap、预编译包或本地安装，不要为了低版本 CMake 反向降低项目配置质量。

### 调试与性能分析工具

```bash
sudo apt install -y \
  valgrind \
  linux-tools-common \
  linux-tools-generic \
  strace ltrace \
  tcpdump \
  tshark
```

WSL2 中部分 `perf` 功能可能受限。可以先用：

- AddressSanitizer；
- UndefinedBehaviorSanitizer；
- Valgrind；
- 项目内 CSV 指标；
- `time`、`top`、`htop`；
- `strace`；
- `tcpdump`。

最终用于简历的数据，建议在同一环境重复跑 3 次以上，避免 WSL2 背景负载造成误判。

### vcpkg

推荐放在项目同级工具目录，避免散落：

```bash
mkdir -p ~/zz/cpp/tools
cd ~/zz/cpp/tools

git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh
```

写入 Shell 配置：

```bash
echo 'export VCPKG_ROOT=$HOME/zz/cpp/tools/vcpkg' >> ~/.bashrc
echo 'export PATH=$VCPKG_ROOT:$PATH' >> ~/.bashrc
source ~/.bashrc
```

检查：

```bash
echo "$VCPKG_ROOT"
"$VCPKG_ROOT/vcpkg" version
```

### Unity

服务端不依赖 Unity。Unity 只作为可视化测试客户端。

推荐方式：

- C++ 服务端：WSL2 Linux 内运行；
- Unity Editor：Windows 宿主机或 Linux 桌面环境；
- Unity 客户端：通过 UDP 连接 `127.0.0.1:27020` 或 WSL2 IP；
- 不使用 C++ 原生插件，不需要把 Linux `.so` 复制进 Unity。

如果 Unity 在 Windows 中运行，优先测试：

```text
Host: 127.0.0.1
Port: 27020
```

如果失败，在 WSL2 中执行：

```bash
ip addr show eth0
```

找到 `inet` 后面的 IP，再让 Unity 连接该地址。

### 网络抓包工具

Linux 侧：

```bash
sudo tcpdump -i any udp port 27020 -nn
```

保存为 pcap：

```bash
sudo tcpdump -i any udp port 27020 -w out/trace/zephyrsync_udp.pcap
```

Windows 侧也可以用 Wireshark 查看 UDP 包。项目自己的 `zephyr_packet_dump` 用于解析协议层字段，tcpdump/Wireshark 用于确认网络层是否真的发包。

## 5.3 推荐目录

当前项目路径建议保持：

```text
~/zz/cpp/project/ZephyrSync
~/zz/cpp/project/UnitySpaceShooter
~/zz/cpp/project/BossRoom
~/zz/cpp/tools/vcpkg
```

避免：

- 把 C++ 源码放在 `/mnt/c/...` 下频繁编译；
- 中文路径；
- OneDrive 同步目录；
- 过深目录；
- 空格和特殊符号过多的路径。

WSL2 下优先使用 Linux 文件系统：

```bash
cd ~/zz/cpp/project/ZephyrSync
```

不要长期这样编译：

```bash
cd /mnt/c/Users/xxx/Desktop/ZephyrSync
```

## 5.4 首次构建命令

进入项目根目录：

```bash
cd ~/zz/cpp/project/ZephyrSync
```

配置 Debug：

```bash
cmake --preset linux-gcc-debug
```

构建 Debug：

```bash
cmake --build --preset linux-gcc-debug
```

运行测试：

```bash
ctest --preset linux-gcc-debug
```

Release 构建：

```bash
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release
ctest --preset linux-gcc-release
```

ASan 构建：

```bash
cmake --preset linux-clang-asan
cmake --build --preset linux-clang-asan
ctest --preset linux-clang-asan
```

## 5.5 WSL2 UDP 注意事项

### 服务端绑定地址

开发阶段建议：

```text
0.0.0.0:27020
```

只监听本机回环也可以：

```text
127.0.0.1:27020
```

但如果 Windows Unity 访问失败，优先改成 `0.0.0.0` 并检查防火墙。

### 查看端口占用

```bash
ss -lunp | grep 27020
```

### 本机连通性测试

服务端启动后，可以用 `nc` 做基础 UDP 测试：

```bash
echo "ping" | nc -u -w1 127.0.0.1 27020
```

项目协议不是纯文本，`nc` 只能用于确认端口收包，不用于协议验证。

### 防火墙

WSL2 通常不需要额外配置 Linux 防火墙。如果你启用了 UFW，需要放行 UDP：

```bash
sudo ufw allow 27020/udp
```

Windows 防火墙也可能拦截 Unity Editor 的 UDP 出站或入站访问，遇到 Unity 连不上时要一起检查。

# 6. 构建系统设计

## 6.1 根 CMakeLists.txt

建议初始结构：

```cmake
cmake_minimum_required(VERSION 3.28)

project(
    ZephyrSync
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ZEPHYR_BUILD_TESTS "Build ZephyrSync tests" ON)
option(ZEPHYR_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(ZEPHYR_ENABLE_GNS "Enable GameNetworkingSockets backend" OFF)
option(ZEPHYR_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ZEPHYR_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)

add_subdirectory(core)
add_subdirectory(sdk/cpp)
add_subdirectory(apps/zephyr_server)
add_subdirectory(apps/zephyr_test_client)
add_subdirectory(apps/zephyr_bot)

if(ZEPHYR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ZEPHYR_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
```

Linux 下不需要设置 GCC/Clang Runtime。运行库、Socket 生命周期和系统调用全部按 POSIX 处理。

## 6.2 CMakePresets.json

Linux 下推荐使用单配置 Ninja，并把 Debug、Release、ASan 分成不同 preset：

```json
{
  "version": 6,
  "cmakeMinimumRequired": {
    "major": 3,
    "minor": 28,
    "patch": 0
  },
  "configurePresets": [
    {
      "name": "linux-gcc-debug",
      "displayName": "Linux GCC Debug",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/out/build/linux-gcc-debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_CXX_COMPILER": "g++",
        "CMAKE_TOOLCHAIN_FILE": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake",
        "VCPKG_TARGET_TRIPLET": "x64-linux",
        "ZEPHYR_BUILD_TESTS": "ON",
        "ZEPHYR_BUILD_BENCHMARKS": "OFF",
        "ZEPHYR_ENABLE_GNS": "OFF"
      }
    },
    {
      "name": "linux-gcc-release",
      "displayName": "Linux GCC RelWithDebInfo",
      "inherits": "linux-gcc-debug",
      "binaryDir": "${sourceDir}/out/build/linux-gcc-release",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "RelWithDebInfo"
      }
    },
    {
      "name": "linux-clang-debug",
      "displayName": "Linux Clang Debug",
      "inherits": "linux-gcc-debug",
      "binaryDir": "${sourceDir}/out/build/linux-clang-debug",
      "cacheVariables": {
        "CMAKE_CXX_COMPILER": "clang++",
        "CMAKE_BUILD_TYPE": "Debug"
      }
    },
    {
      "name": "linux-clang-asan",
      "displayName": "Linux Clang ASan UBSan",
      "inherits": "linux-clang-debug",
      "binaryDir": "${sourceDir}/out/build/linux-clang-asan",
      "cacheVariables": {
        "ZEPHYR_ENABLE_ASAN": "ON",
        "ZEPHYR_ENABLE_UBSAN": "ON"
      }
    }
  ],
  "buildPresets": [
    {
      "name": "linux-gcc-debug",
      "configurePreset": "linux-gcc-debug"
    },
    {
      "name": "linux-gcc-release",
      "configurePreset": "linux-gcc-release"
    },
    {
      "name": "linux-clang-debug",
      "configurePreset": "linux-clang-debug"
    },
    {
      "name": "linux-clang-asan",
      "configurePreset": "linux-clang-asan"
    }
  ],
  "testPresets": [
    {
      "name": "linux-gcc-debug",
      "configurePreset": "linux-gcc-debug",
      "output": {
        "outputOnFailure": true
      }
    },
    {
      "name": "linux-gcc-release",
      "configurePreset": "linux-gcc-release",
      "output": {
        "outputOnFailure": true
      }
    },
    {
      "name": "linux-clang-asan",
      "configurePreset": "linux-clang-asan",
      "output": {
        "outputOnFailure": true
      }
    }
  ]
}
```

如果本机 GCC 版本过低，优先使用 `linux-clang-debug`。如果 vcpkg 拉取依赖过慢，可以先只保留 GTest，等 M1/M2 稳定后再加入 benchmark 和 GameNetworkingSockets。

## 6.3 vcpkg.json

MVP 仅把测试库作为必需第三方依赖：

```json
{
  "name": "zephyrsync",
  "version-string": "0.1.0",
  "dependencies": [
    "gtest"
  ],
  "features": {
    "benchmarks": {
      "description": "Build Google Benchmark targets",
      "dependencies": [
        "benchmark"
      ]
    },
    "gns": {
      "description": "Enable GameNetworkingSockets transport",
      "dependencies": [
        "gamenetworkingsockets"
      ]
    }
  }
}
```

第一轮构建稳定后，再为 vcpkg 增加固定 `builtin-baseline`，保证依赖版本可复现。

## 6.4 编译规则

所有目标统一：

- x86_64；
- C++20；
- Debug 使用 `-O0 -g3`；
- Release/RelWithDebInfo 使用 `-O2 -g`；
- GCC/Clang 开启 `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`；
- 项目代码警告尽量按错误处理，第三方库警告不得污染项目代码；
- Debug/ASan 构建优先发现越界、UAF、未定义行为；
- 不使用编译器扩展作为协议或核心逻辑前提；
- 不把 Linux 系统调用散落在业务模块中。

建议封装成 CMake 函数：

```cmake
function(zephyr_apply_common_options target)
    target_compile_features(${target} PUBLIC cxx_std_20)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )
    endif()
endfunction()
```

Sanitizer 建议只在 Clang Debug preset 中打开：

```cmake
if(ZEPHYR_ENABLE_ASAN AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address)
endif()

if(ZEPHYR_ENABLE_UBSAN AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${target} PRIVATE -fsanitize=undefined)
    target_link_options(${target} PRIVATE -fsanitize=undefined)
endif()
```

# 7. 编码规范

## 7.1 命名

| 类型 | 风格 | 示例 |
|---|---|---|
| 类型、类、枚举 | PascalCase | `SnapshotHistory` |
| 函数、局部变量 | snake_case | `encode_snapshot` |
| 成员变量 | `name_` | `socket_` |
| 常量 | `kPascalCase` | `kMaxDatagramBytes` |
| 宏 | `ZEPHYR_UPPER_CASE` | `ZEPHYR_ASSERT` |
| 文件 | snake_case | `snapshot_history.cpp` |

## 7.2 C++ 使用约束

推荐使用：

- `std::span`；
- `std::byte`；
- `std::chrono`；
- `std::array`；
- `std::vector`；
- `std::optional`；
- `std::unique_ptr`；
- 明确宽度整数类型。

禁止：

- 将 C++ 结构体直接 `sendto()`；
- 在协议层依赖 `#pragma pack`；
- 在热路径频繁 `new/delete`；
- 使用系统时间作为模拟时间；
- 使用 `float == float` 判断同步结果；
- 客户端直接提交位置、血量或命中结果。

## 7.3 错误处理

网络包解析不抛异常，使用明确返回值：

```cpp
enum class DecodeError {
    None,
    BufferTooSmall,
    InvalidMagic,
    UnsupportedVersion,
    InvalidLength,
    UnknownMessage,
    ValueOutOfRange
};
```

解析失败后：

- 记录受限频率日志；
- 增加协议错误计数；
- 丢弃当前包；
- 达到阈值后断开连接。

---

# 8. Transport 传输层设计

## 8.1 ITransport 接口

```cpp
using ConnectionId = std::uint32_t;

class ITransportListener {
public:
    virtual void on_connected(ConnectionId id) = 0;
    virtual void on_disconnected(ConnectionId id, int reason) = 0;
    virtual void on_data(
        ConnectionId id,
        std::span<const std::byte> payload) = 0;
    virtual ~ITransportListener() = default;
};

class ITransport {
public:
    virtual bool start_server(std::uint16_t port) = 0;
    virtual bool start_client(const Endpoint& endpoint) = 0;
    virtual void stop() = 0;

    virtual bool send(
        ConnectionId id,
        std::span<const std::byte> payload) = 0;

    virtual void poll(ITransportListener& listener) = 0;

    virtual ~ITransport() = default;
};
```

## 8.2 Linux Socket 生命周期

Linux 不需要 `WSAStartup` / `WSACleanup`。为了保持跨平台边界，可以保留一个轻量 `SocketRuntime`，在 Linux 下作为 no-op：

```cpp
class SocketRuntime {
public:
    SocketRuntime() = default;
    ~SocketRuntime() = default;

    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;
};
```

真正需要封装的是：

- 文件描述符生命周期；
- `close(fd)`；
- `errno` 到项目错误码的转换；
- 非阻塞模式设置；
- `EAGAIN` / `EWOULDBLOCK` 处理；
- `EINTR` 重试策略。

建议使用 RAII 管理 socket fd：

```cpp
class SocketHandle {
public:
    SocketHandle() = default;
    explicit SocketHandle(int fd) noexcept;
    ~SocketHandle();

    SocketHandle(SocketHandle&& other) noexcept;
    SocketHandle& operator=(SocketHandle&& other) noexcept;

    SocketHandle(const SocketHandle&) = delete;
    SocketHandle& operator=(const SocketHandle&) = delete;

    [[nodiscard]] int get() const noexcept;
    [[nodiscard]] bool valid() const noexcept;
    int release() noexcept;
    void reset(int fd = -1) noexcept;

private:
    int fd_ = -1;
};
```

## 8.3 UDP Socket 要求

MVP 使用 Linux POSIX UDP：

- IPv4；
- `socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)`；
- `bind`；
- `sendto`；
- `recvfrom`；
- `fcntl(fd, F_SETFL, O_NONBLOCK)`；
- `poll` 作为 MVP 事件轮询；
- 读取直到 `EAGAIN` / `EWOULDBLOCK`；
- 系统调用被信号打断时处理 `EINTR`；
- 服务端默认端口 `27020`。

后续可以扩展：

- IPv6；
- `epoll`；
- `recvmmsg/sendmmsg` 批量收发；
- `io_uring`；
- GameNetworkingSockets 后端。

第一版不要一开始上 `epoll` 或 `io_uring`。先用 `poll + 非阻塞 UDP` 跑通同步闭环，再用指标判断是否需要优化网络收发。

## 8.4 MTU 策略

```cpp
constexpr std::size_t kMaxDatagramBytes = 1200;
```

原则：

- 高频 Snapshot 不进行 IP 分片；
- Snapshot 超出预算时，按优先级截断并延后低优先级实体；
- 大型可靠控制消息后续再实现应用层分片；
- 单个解析器永远不接受超过配置上限的数据包。

## 8.5 连接状态机

```text
Disconnected
    ↓ ConnectRequest
Challenging
    ↓ ConnectConfirm
Connected
    ↓ timeout / Disconnect
Closing
    ↓
Disconnected
```

默认参数：

| 参数 | 默认值 |
|---|---:|
| 握手重试间隔 | 250 ms |
| 握手最大等待 | 3 s |
| KeepAlive 间隔 | 1 s |
| 连接超时 | 10 s |
| 最大待连接数 | 128 |
| MVP 最大在线客户端 | 64 |

## 8.6 连接握手

### ConnectRequest

```text
client_nonce       uint64
protocol_version   uint8
client_build       uint32
```

### ConnectChallenge

```text
client_nonce       uint64
server_nonce       uint64
challenge_token    uint64
server_tick        uint32
```

### ConnectConfirm

```text
client_nonce       uint64
server_nonce       uint64
challenge_token    uint64
```

### ConnectAccept

```text
session_id         uint32
connection_id      uint32
player_entity_id   uint32
server_tick        uint32
simulation_hz      uint16
snapshot_hz        uint16
```

MVP 的 Challenge Token 用于防止简单伪造和错误端点接入，不宣称具备商用密码学安全性。

## 8.7 包序列号与 ACK

包序列号使用 `uint16_t`，允许回绕。

```cpp
constexpr bool sequence_more_recent(
    std::uint16_t a,
    std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}
```

ACK 语义：

```text
ack_sequence：最近收到的包序号
ack_bits bit 0：ack_sequence - 1
ack_bits bit 1：ack_sequence - 2
...
ack_bits bit 31：ack_sequence - 32
```

必须为以下情况编写测试：

- 连续序列；
- 丢包；
- 乱序；
- 重复包；
- `65535 → 0` 回绕。

## 8.8 RTT 与 RTO

记录每个发送包的发送时间，包被 ACK 后计算采样 RTT。

初始实现：

```text
smoothed_rtt = lerp(smoothed_rtt, sample_rtt, 0.1)
rtt_variance = lerp(rtt_variance, abs(sample_rtt - smoothed_rtt), 0.1)
rto = clamp(smoothed_rtt + 4 * rtt_variance, 100ms, 2000ms)
```

该公式作为工程初始值，后续通过测试调整。

## 8.9 消息通道

```cpp
enum class Channel : std::uint8_t {
    UnreliableSequenced = 0,
    ReliableOrdered = 1,
    ReliableUnordered = 2
};
```

用途：

| 通道 | 用途 |
|---|---|
| UnreliableSequenced | InputBundle、Snapshot、Ping/Pong |
| ReliableOrdered | Spawn 之外的关键控制事件、地图切换、稳定配置 |
| ReliableUnordered | 可独立处理的大型可靠块，后置功能 |

MVP 最先完成 `UnreliableSequenced`，可靠通道在状态同步闭环稳定后实现。

## 8.10 可靠消息实现原则

- 每条可靠消息有独立序号；
- 发送方保存未确认消息；
- 一个包可以携带多条消息；
- 记录“包序号 → 所携带可靠消息”；
- 包被 ACK 后，对应可靠消息视为已确认；
- Reliable Ordered 接收方按消息序号排序；
- 最大缓存窗口固定，例如 64 条；
- 超过最大重试次数后断开连接。

## 8.11 网络劣化层

Linux 下可以使用 `tc netem`，但 MVP 仍优先在 Transport 上层实现可复现的应用层网络劣化：

```text
NetworkImpairment
├ latency_ms
├ jitter_ms
├ packet_loss
├ packet_reorder
├ duplicate_rate
└ random_seed
```

原因：

- Bot、服务端和 Unity 测试都能使用同一套弱网逻辑；
- 固定随机种子后更容易复现 Bug；
- 不需要 sudo 权限；
- WSL2 对部分内核网络能力支持不稳定，应用层方案更可控；
- CI 中也能跑基础弱网测试。

`tc netem` 可以作为额外对照手段，不作为唯一测试方式。

示例：

```bash
sudo tc qdisc add dev lo root netem delay 100ms 20ms loss 3%
sudo tc qdisc del dev lo root
```

如果使用 `tc`，必须在报告中明确记录网卡、规则和清理命令，避免测试环境被污染。

## 8.12 Reactor / Reactor / io_uring 与后续演进

MVP 使用非阻塞 UDP + `poll` + 单线程轮询，不急于引入 `epoll`、`io_uring` 或复杂协程框架。

演进路径：

```text
MVP：
非阻塞 UDP Socket
poll 轮询
单模拟线程
每 Tick 轮询网络事件

阶段二：
网络接收线程 + SPSC/MPSC 队列
模拟线程独立运行
编码或 AOI 可异步任务化

阶段三：
epoll Reactor
或 asio 跨平台后端
或 io_uring 异步收发
网关服与战斗服拆分
```

不要在第一版为了“高并发”强行上 `epoll` 或 `io_uring`。游戏战斗同步的首要难点不是连接数量，而是：

- Tick 稳定性；
- 状态复制正确性；
- AOI 过滤有效性；
- 弱网下的预测校正；
- 压测指标可复现。

简历中可以把 `epoll` / `io_uring` / asio 写入 Roadmap，不要在未实现前写成项目成果。

# 9. Protocol 协议设计

## 9.1 字节序

协议明确使用 **Little Endian**。C++ 和 C# 都必须通过显式读写函数转换，不能依赖结构体内存布局。

位流约定：

- 单个整数低位优先写入；
- 字节内 bit 0 为最低位；
- 所有长度在读取前验证；
- 任意失败都不得越界访问。

## 9.2 PacketHeader

线上字段顺序固定：

```text
magic               uint16   0x5A53
protocol_version    uint8
packet_flags        uint8
session_id          uint32
packet_sequence     uint16
ack_sequence        uint16
ack_bits            uint32
sender_tick         uint32
payload_bytes       uint16
```

总长度：22 字节。

```cpp
constexpr std::uint16_t kProtocolMagic = 0x5A53;
constexpr std::uint8_t kProtocolVersion = 1;
```

## 9.3 MessageFrame

```text
message_type        uint8
channel             uint8
message_flags       uint8
reserved            uint8
message_sequence    uint16
body_bytes          uint16
body                byte[body_bytes]
```

每个包可聚合多条 MessageFrame，但聚合后的总长度不得超过 1200 字节。

## 9.4 消息类型

```cpp
enum class MessageType : std::uint8_t {
    ConnectRequest = 1,
    ConnectChallenge = 2,
    ConnectConfirm = 3,
    ConnectAccept = 4,
    Disconnect = 5,
    KeepAlive = 6,
    Ping = 7,
    Pong = 8,
    InputBundle = 9,
    Snapshot = 10,
    SnapshotAck = 11,
    FireCommand = 12,
    ServerEvent = 13
};
```

## 9.5 ByteWriter / ByteReader

接口示例：

```cpp
class ByteWriter {
public:
    explicit ByteWriter(std::span<std::byte> buffer);

    bool write_u8(std::uint8_t value);
    bool write_u16(std::uint16_t value);
    bool write_u32(std::uint32_t value);
    bool write_u64(std::uint64_t value);
    bool write_i16(std::int16_t value);
    bool write_bytes(std::span<const std::byte> bytes);
    bool write_var_u32(std::uint32_t value);

    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool ok() const noexcept;
};
```

Reader 必须采用相同接口，并且在读取前检查剩余字节数。

## 9.6 BitWriter / BitReader

支持：

```cpp
bool write_bits(std::uint32_t value, std::uint32_t bit_count);
bool write_bool(bool value);
bool align_to_byte();
```

第一阶段先实现 ByteWriter，跑通闭环后再引入 BitWriter。不要一开始同时调试 UDP、位流和 Unity。

## 9.7 输入消息 InputBundle

客户端每个网络发送周期携带最近 1～4 条未确认输入，使用冗余降低丢包影响。

```text
latest_client_tick          uint32
latest_snapshot_ack         uint16
command_count               uint8
commands[command_count]
```

单条命令：

```text
input_sequence              uint16
client_tick                 uint32
move_x                      int8
move_y                      int8
aim_angle                   uint16
buttons                     uint16
```

约束：

- `move_x/move_y` 范围 `[-127, 127]`；
- `aim_angle` 映射 `[0, 65535] → [0°, 360°)`；
- 服务端按 `input_sequence` 去重；
- 每个客户端每 Tick 最多消费一条输入；
- 缺失输入时短时间沿用最后有效输入；
- 超过允许窗口的旧输入直接丢弃。

## 9.8 Snapshot 消息

```text
snapshot_id                 uint16
baseline_id                 uint16
server_tick                 uint32
last_processed_input        uint16
spawn_count                 varuint
update_count                varuint
remove_count                varuint
spawn_entries[]
update_entries[]
remove_entries[]
```

`baseline_id = 0xFFFF` 表示全量关键帧。

### SpawnEntry

```text
entity_id                   varuint
prefab_id                   uint16
full_state                  EntityState
```

### UpdateEntry

```text
entity_id                   varuint
changed_mask                uint16
changed_fields              variable
```

### RemoveEntry

```text
entity_id                   varuint
reason                      uint8
```

Reason：

```text
0 = Destroyed
1 = LeftInterest
2 = Replaced
```

## 9.9 EntityState

MVP 的实体状态：

```cpp
struct EntityState {
    std::uint32_t entity_id;
    std::uint16_t prefab_id;

    float position_x;
    float position_y;
    float velocity_x;
    float velocity_y;
    float rotation_deg;

    std::uint16_t health;
    std::uint16_t state_flags;
};
```

Changed Mask：

```text
bit 0  position_x
bit 1  position_y
bit 2  velocity_x
bit 3  velocity_y
bit 4  rotation
bit 5  health
bit 6  state_flags
bit 7  animation_state（后续）
```

## 9.10 量化规则

### 位置

范围：`[-1024m, 1023.96875m]`  
精度：`1/32m`  
存储：`int16`

```text
encoded = round(clamp(value, min, max) * 32)
decoded = encoded / 32.0
```

### 速度

范围：`[-64m/s, 63.984375m/s]`  
精度：`1/64m/s`  
存储：`int16`

### 旋转

```text
uint16 0      → 0°
uint16 65535  → 接近 360°
```

### 生命值

MVP 直接使用 `uint16`，位流阶段再根据最大生命值压缩。

## 9.11 协议版本策略

- `protocol_version` 不匹配时拒绝连接；
- 每次破坏性协议修改必须递增版本；
- C++ 和 C# 各自保留同一组协议测试向量；
- 不允许客户端静默忽略未知关键消息；
- 非关键扩展消息可通过 flags 标记为可跳过。

---

# 10. 权威模拟设计

## 10.1 Tick 参数

默认：

```text
Simulation Tick：60 Hz
Snapshot Rate：20 Hz
History Rate：60 Hz
```

即每 3 个模拟 Tick 生成一次网络快照。

## 10.2 主循环

```cpp
using Clock = std::chrono::steady_clock;

while (running) {
    transport.poll(listener);

    const auto now = Clock::now();
    accumulator += now - previous;
    previous = now;

    int catch_up_ticks = 0;
    while (accumulator >= fixed_delta && catch_up_ticks < 4) {
        consume_inputs();
        simulate_fixed_tick();
        save_history();

        if (server_tick % snapshot_interval == 0) {
            build_and_send_snapshots();
        }

        ++server_tick;
        accumulator -= fixed_delta;
        ++catch_up_ticks;
    }

    if (catch_up_ticks == 4 && accumulator >= fixed_delta) {
        metrics.record_tick_overrun();
        accumulator = std::min(accumulator, fixed_delta);
    }

    sleep_until_next_work();
}
```

## 10.3 时间原则

- 使用 `std::chrono::steady_clock`；
- 模拟逻辑使用固定 `delta_time`；
- 不使用墙上时钟推进游戏；
- 服务器 Tick 使用无符号整数；
- 网络时间只用于 RTT、日志和 Tick 映射。

## 10.4 输入缓冲

每个玩家维护：

```cpp
struct PlayerInputState {
    std::uint16_t last_received_sequence;
    std::uint16_t last_processed_sequence;
    InputCommand last_valid_input;
    InputRingBuffer pending_inputs;
};
```

处理规则：

1. 验证范围；
2. 丢弃重复输入；
3. 丢弃过旧输入；
4. 限制单秒输入数量；
5. 以序列号顺序进入缓冲；
6. 当前 Tick 缺失时使用最后有效输入；
7. 连续缺失超过阈值后使用零输入。

## 10.5 移动模型

第一版不要使用 Unity Rigidbody 作为服务端权威依据。C++ 和 C# 都实现同一套简单运动模型：

```text
方向输入归一化
速度朝目标速度加速
无输入时减速
位置 += 速度 × fixed_delta
与静态 AABB / 圆形障碍执行简单碰撞修正
```

建议参数：

```text
最大速度：8 m/s
加速度：30 m/s²
减速度：40 m/s²
玩家碰撞体：圆形，半径 0.45m
```

这些参数放在共享文档和两端常量文件中。

## 10.6 实体 ID

```cpp
using EntityId = std::uint32_t;
```

规则：

- `0` 为无效 ID；
- 服务端唯一分配；
- 连接断开后实体进入销毁流程；
- ID 在单次服务器进程中不复用，或延迟足够长后再复用；
- 客户端不能指定 EntityId。

## 10.7 弹体和技能

### 第一阶段

射击只发送操作意图：

```text
input_sequence
client_tick
aim_angle
weapon_id
```

服务端生成弹体或执行射线检测。

### 第二阶段

支持：

- 弹体实体；
- 冷却；
- 弹药；
- 伤害；
- 死亡和重生；
- 命中回溯。

---

# 11. 客户端预测与校正

## 11.1 本地预测

每次本地固定 Tick：

1. 采集输入；
2. 创建 InputCommand；
3. 保存到未确认输入历史；
4. 立即执行相同移动逻辑；
5. 周期性打包发送最近输入。

## 11.2 服务端确认

每个 Snapshot 包含：

```text
last_processed_input
```

客户端收到后：

1. 将本地玩家恢复到服务端权威状态；
2. 删除序号不大于确认值的输入；
3. 按顺序重放剩余输入；
4. 得到新的预测状态；
5. 计算校正误差。

## 11.3 校正策略

```text
误差 < 0.05m：忽略
0.05m ≤ 误差 < 0.5m：视觉平滑修正
误差 ≥ 0.5m：立即纠正逻辑状态，视觉在短时间内追赶
```

逻辑状态和渲染状态分离：

```text
PredictedState：用于下一次模拟
VisualTransform：用于平滑显示
```

## 11.4 跨语言非确定性

C++ 和 C# 浮点计算不保证逐位一致，因此：

- 使用简单、明确的运动公式；
- 不把 Unity PhysX 作为预测核心；
- 使用容差比较；
- 由服务端周期性校正；
- 在测试中统计误差，而不是要求逐位相同。

---

# 12. 远端实体插值

## 12.1 Snapshot Buffer

客户端为远端实体维护带 Tick 的状态队列：

```text
[tick 100, state A]
[tick 103, state B]
[tick 106, state C]
```

客户端渲染时间落后服务端一定窗口，例如 100ms：

```text
render_tick = estimated_server_tick - interpolation_delay_ticks
```

## 12.2 插值规则

- 位置：线性插值；
- 旋转：最短角插值；
- 离散状态：在目标 Tick 切换；
- 状态缺失时间较短：允许有限外推；
- 超过最大外推时间：冻结或隐藏网络异常标识。

默认参数：

| 参数 | 默认值 |
|---|---:|
| 插值延迟 | 100 ms |
| 最大外推 | 150 ms |
| 缓冲上限 | 32 个状态 |

## 12.3 自适应插值

MVP 使用固定插值延迟。后续可根据抖动动态调整：

```text
interpolation_delay = base_delay + jitter_margin
```

---

# 13. 状态复制与 Delta Snapshot

## 13.1 每客户端复制上下文

```cpp
struct ReplicationContext {
    std::uint16_t next_snapshot_id;
    std::uint16_t last_acked_snapshot;
    SnapshotHistory history;
    EntitySet visible_entities;
    BandwidthBudget budget;
};
```

## 13.2 Baseline 选择

优先使用客户端明确确认且仍保存在历史中的 Snapshot。

情况处理：

| 情况 | 行为 |
|---|---|
| Baseline 存在 | 发送 Delta |
| Baseline 已过期 | 发送全量关键帧 |
| 客户端首次连接 | 发送全量关键帧 |
| 实体首次进入 AOI | 对该实体发送完整状态 |
| 协议校验失败 | 触发全量重同步或断开 |

## 13.3 Snapshot History

建议：

```text
每客户端保留最近 64 个已发送快照
或最多保留 3 秒，以较小者为准
```

历史对象应保存逻辑状态或已量化状态。为了保证 Delta 比较与线上表示一致，推荐保存已量化状态。

## 13.4 周期性关键帧

即使 Delta 工作正常，也每 2 秒发送一次全量关键帧，用于：

- 防止长时间状态漂移；
- 恢复 Baseline 丢失；
- 简化问题定位。

关键帧频率可通过配置调整。

## 13.5 带宽预算

每客户端维护令牌桶或每秒预算：

```text
默认目标下行预算：64 KB/s
瞬时单包上限：1200 bytes
```

该数值是开发目标，不是最终性能结论。最终报告必须记录开发机器、实体数量和测试条件。

## 13.6 优先级评分

```text
priority =
    base_priority
  + distance_weight
  + threat_weight
  + changed_recently_weight
  + starvation_age_weight
```

优先级顺序示例：

```text
本地玩家关键状态
> 近距离敌对玩家
> 即将命中的弹体
> 近距离普通玩家
> NPC
> 远距离非关键实体
> 装饰实体
```

## 13.7 饥饿保护

实体每次未被选中发送时增加 `starvation_age`。等待越久，优先级越高，避免低优先级实体永久不同步。

---

# 14. AOI 兴趣管理

## 14.1 Uniform Grid

场景划分为固定尺寸网格：

```text
Cell Size：10m × 10m
Enter Radius：20m
Exit Radius：24m
```

实体维护：

```cpp
struct SpatialEntry {
    EntityId entity_id;
    CellCoord cell;
    Vector2 position;
    std::uint32_t category_mask;
};
```

## 14.2 更新流程

每个 Tick：

1. 检查实体是否跨格；
2. 更新网格成员；
3. 按一定频率为玩家查询邻近网格；
4. 执行精确距离判断；
5. 计算 Enter、Stay、Leave 集合；
6. 将集合交给 Replication。

AOI 可以先以 20Hz 更新，不必与 60Hz 模拟完全相同。

## 14.3 边界滞后

```text
进入：distance <= 20m
保持：20m < distance <= 24m 且已经可见
离开：distance > 24m
```

防止实体在边界附近频繁 Spawn/Leave。

## 14.4 复杂度表述

```text
朴素遍历：O(P × E)
Uniform Grid：O(P × (C + K))
```

其中：

- `P`：玩家数量；
- `E`：总实体数量；
- `C`：查询网格数；
- `K`：附近候选实体数。

不在简历中写成不准确的 `O(n²) → O(1)`。

## 14.5 AOI 方案取舍与面试口径

ZephyrSync 第一版选择 Uniform Grid，本质上就是常见“九宫格 AOI”的工程化版本，适合 2D Space Shooter 和小规模 Boss Room Slice。

| 方案 | 优点 | 缺点 | 本项目策略 |
|---|---|---|---|
| 全场遍历 | 实现简单 | P × E 成本高，实体多时不可扩展 | 只作为 Benchmark 对照组 |
| 九宫格 / Uniform Grid | 简单、稳定、适合均匀分布场景 | 热点区域候选数量仍可能变大 | MVP 主方案 |
| 十字链表 | 适合大规模 MMO 场景和频繁范围查询 | 实现复杂，边界情况多 | Roadmap，不进入 MVP |
| 四叉树 / BVH | 适合非均匀空间分布 | 更新成本和实现复杂度更高 | 暂不实现 |

面试表达：

```text
我没有一上来实现最复杂的十字链表，而是先用 Uniform Grid 做出可测数据。
因为项目场景是 2D 射击和小规模房间战斗，网格 AOI 足够验证兴趣管理、Enter/Leave、边界滞后和带宽预算。
后续如果扩展到大世界或 MMO，再评估十字链表或分层空间索引。
```

这比直接写“我实现了高级 AOI 算法”更稳，也更符合工程取舍。

---


---

# 15. 延迟补偿

## 15.1 历史数据

服务端保存最近一段时间的关键碰撞状态：

```cpp
struct HistoricalState {
    std::uint32_t server_tick;
    Vector2 position;
    float rotation_deg;
    Circle hit_circle;
};
```

默认最大回溯窗口：

```text
250 ms
```

按 60Hz 计算，至少保存 16 个 Tick，实际建议保存 32 个 Tick。

## 15.2 FireCommand

```text
input_sequence      uint16
client_tick         uint32
weapon_id           uint16
aim_angle           uint16
shot_sequence       uint16
```

客户端只提交射击意图，不提交目标和命中结果。

## 15.3 Tick 映射

通过 Ping/Pong 和输入到达时间估算：

```text
client_tick ↔ estimated_server_tick
```

服务端计算目标回溯 Tick 时考虑：

- 已测量 RTT；
- 客户端 Tick 与服务器 Tick 的偏移；
- 命令到达时的服务器 Tick；
- 最大回溯窗口；
- 不允许未来 Tick。

## 15.4 命中流程

1. 校验武器、冷却、弹药和射速；
2. 校验 `shot_sequence` 未重复；
3. 估算历史 Tick；
4. 限制到允许回溯窗口；
5. 对相关目标查找前后历史状态；
6. 插值得到历史碰撞体；
7. 执行射线或圆形检测；
8. 在当前世界中结算伤害；
9. 记录回溯 Tick 和命中结果。

不要整体修改当前世界状态后再恢复。MVP 优先在临时历史碰撞集合中完成检测，减少状态污染。

## 15.5 安全限制

- 不接受未来时间；
- 不接受超过窗口的旧射击；
- 不接受重复射击序号；
- 限制单位时间射击命令数；
- 校验武器射速和弹药；
- 限制相邻输入的瞄准角突变；
- 最终伤害始终由服务端结算。

---

# 16. Unity C# SDK

## 16.1 SDK 结构

```text
com.jiezcode.zephyrsync/
├ package.json
└ Runtime/
   ├ Transport/
   │  ├ UdpClientTransport.cs
   │  ├ NetworkThread.cs
   │  └ ReceivedDatagram.cs
   ├ Protocol/
   │  ├ ProtocolConstants.cs
   │  ├ ByteReader.cs
   │  ├ ByteWriter.cs
   │  ├ PacketDecoder.cs
   │  ├ PacketEncoder.cs
   │  └ Messages.cs
   ├ Prediction/
   │  ├ InputCommand.cs
   │  ├ InputHistory.cs
   │  ├ PredictedState.cs
   │  └ Reconciliation.cs
   ├ Interpolation/
   │  ├ SnapshotBuffer.cs
   │  └ RemoteInterpolator.cs
   └ UnityIntegration/
      ├ ZephyrClientBehaviour.cs
      ├ EntityViewRegistry.cs
      ├ NetworkEntityView.cs
      └ NetworkDebugOverlay.cs
```

## 16.2 线程模型

推荐：

- 网络线程负责 `ReceiveFrom`；
- 收到的数据进入线程安全队列；
- Unity 主线程在 `Update` 中取出并解码；
- Transform、GameObject 和 UI 只能在 Unity 主线程更新；
- 发送可以从主线程排队，由网络线程实际发送。

第一版允许少量分配，协议稳定后再引入：

- `ArrayPool<byte>`；
- 缓冲区池；
- 无分配解析；
- 批量消息处理。

## 16.3 Unity 固定 Tick

不要直接依赖不同帧率下的 `Update` 进行预测。SDK 维护自己的固定模拟步长，或使用 `FixedUpdate` 并确保与协议 Tick 一致。

推荐：

```text
输入采样：每渲染帧
预测模拟：60Hz 固定步长
网络发送：60Hz，可聚合输入
远端渲染：每渲染帧插值
```

## 16.4 Space Shooter 接入

### 保留

- 场景；
- 飞船和陨石资源；
- 摄像机；
- 动画、音效、UI；
- 对象池；
- 视觉碰撞效果。

### 替换

- 本地 Transform 直接作为网络真值；
- 客户端伤害结算；
- 客户端弹体命中判定；
- 原有多人网络组件。

### 新增

```text
ZephyrBootstrap
LocalPlayerInput
LocalPredictionController
RemoteEntityPresenter
ProjectilePresenter
NetworkDebugOverlay
```

## 16.5 Boss Room Slice 接入

不要直接重写整个 Boss Room。只选取：

- 一个房间；
- 两种角色；
- 一个近战技能；
- 一个远程技能；
- 冷却、伤害和死亡；
- 少量敌人或玩家目标。

验证内容：

- 技能开始和取消；
- 技能事件可靠传输；
- 本地移动预测；
- 远端插值；
- 近战和远程命中；
- 延迟补偿；
- 权威伤害结算。

Boss Room 原有 NGO、Lobby、Relay、Authentication 不作为 ZephyrSync 依赖。可保留资源和玩法代码，但网络职责由 ZephyrSync SDK 接管。

## 16.6 Debug Overlay

Unity 画面显示：

```text
Connection State
RTT / Jitter / Loss
Client Tick / Server Tick
Snapshot Buffer Size
Last Snapshot ID
Last Confirmed Input
Prediction Error
Corrections Per Second
Bytes In / Bytes Out
Visible Entity Count
```

该面板是演示视频的重要组成部分。

---

# 17. Headless Bot 设计

## 17.1 目标

使用单个 C++ 进程模拟多个虚拟客户端，不启动 Unity 窗口。

## 17.2 Bot 行为

```text
BotClient
├ Connection State
├ Input Generator
├ Snapshot Decoder
├ Snapshot ACK
├ State Validator
├ Fire Scheduler
└ Per-client Metrics
```

移动模式：

- idle；
- random；
- circle；
- patrol；
- converge；
- scripted。

## 17.3 命令行

```bash
./out/build/linux-gcc-release/apps/zephyr_bot/zephyr_bot \
  --host 127.0.0.1 \
  --port 27020 \
  --clients 200 \
  --duration 300 \
  --move-pattern random \
  --fire-rate 2 \
  --latency 100 \
  --jitter 20 \
  --packet-loss 0.03 \
  --seed 20260703
```

常用开发期命令：

```bash
./out/build/linux-gcc-debug/apps/zephyr_server/zephyr_server --host 0.0.0.0 --port 27020
./out/build/linux-gcc-debug/apps/zephyr_test_client/zephyr_test_client --host 127.0.0.1 --port 27020
```

## 17.4 状态一致性检查

Bot 检查：

- Snapshot ID 是否合理递增；
- Entity Spawn 后才能 Update；
- Remove 后不得继续更新；
- Baseline 不存在时是否收到全量状态；
- 本地玩家确认输入是否单调推进；
- 解码结果是否在合法范围；
- 长时间运行是否存在内存增长。

---

# 18. 指标与可观测性

## 18.1 服务端指标

### Tick

- Tick Duration P50/P95/P99；
- 最大 Tick Duration；
- Tick Overrun 次数；
- Catch-up Tick 次数。

### 网络

- 收发包数；
- 收发字节数；
- 丢包率估计；
- 重复包；
- 乱序包；
- RTT 和 RTO；
- 可靠消息重传次数。

### 复制

- 每客户端下行带宽；
- Full Snapshot 数量；
- Delta Snapshot 数量；
- Baseline 命中率；
- 平均 Snapshot 大小；
- 平均单实体字节数；
- 被预算延后的实体数。

### AOI

- 查询网格数量；
- 候选实体数量；
- 精确距离检测次数；
- 可见实体数量；
- Enter/Leave 次数；
- AOI 更新时间。

### 延迟补偿

- 回溯请求数；
- 平均回溯 Tick；
- 回溯被截断次数；
- 命中/未命中；
- 单次历史检测耗时。

## 18.2 客户端指标

- Snapshot 到达间隔；
- 缓冲欠载次数；
- 插值延迟；
- 预测误差；
- 每秒校正次数；
- 每秒重放 Tick 数；
- 最大单次重放数量；
- 接收可见实体数。

## 18.3 CSV 输出

目录建议：

```text
out/metrics/<run_id>/
├ server_summary.csv
├ tick_samples.csv
├ client_network.csv
├ replication.csv
├ aoi.csv
├ lag_compensation.csv
└ run_metadata.json
```

`run_metadata.json` 只用于离线报告，可以由简单代码手写，不要求引入 JSON 网络协议依赖。

必须记录：

- CPU 型号；
- 内存；
- Linux 发行版；
- Kernel 版本；
- 是否 WSL2；
- 编译器与版本；
- CMake preset；
- 构建配置；
- Git Commit；
- 客户端数量；
- 实体数量；
- 网络参数；
- 运行时长。

WSL2 示例元数据：

```json
{
  "os": "Linux / WSL2",
  "kernel": "6.6.87.2-microsoft-standard-WSL2",
  "arch": "x86_64",
  "compiler": "g++",
  "cmake_preset": "linux-gcc-release",
  "build_type": "RelWithDebInfo"
}
```

## 18.4 求职版最小硬指标面板

ZephyrSync 最终必须产出一组硬指标，否则项目容易停留在“功能演示”。

最低要求：

| 指标 | 为什么重要 |
|---|---|
| 单进程 Bot 客户端数量 | 证明不只是两个 Unity 客户端互联 |
| Tick Duration P95/P99 | 证明服务端逻辑帧稳定 |
| 单客户端下行 KB/s | 证明状态同步带宽可控 |
| Full Snapshot vs Delta Snapshot 平均大小 | 证明增量编码有效 |
| AOI 前后可见实体数和下行带宽 | 证明兴趣管理有效 |
| 预测误差平均值和最大值 | 证明客户端预测能收敛 |
| 不同 RTT 下的命中一致率 | 证明延迟补偿有可测收益 |
| 2 小时压测内存曲线 | 证明没有明显资源泄漏 |

没有这些指标，不要在简历里写“高性能”“高并发”“显著优化”。

---


---

# 19. 测试方案

## 19.1 单元测试

### Base

- `sequence_more_recent` 普通情况；
- 序列号回绕；
- Ring Buffer 覆盖；
- 固定 Tick 时间换算。

### Protocol

- ByteWriter/Reader round trip；
- BitWriter/Reader round trip；
- Buffer 不足；
- 非法长度；
- 未知消息；
- 量化边界；
- 量化误差；
- C++ 测试向量生成。

### Transport

- ACK Bitfield；
- 重复包；
- 乱序包；
- 丢包；
- RTT 样本；
- Reliable Ordered 排序；
- 超时断开。

### Replication

- Full Snapshot；
- Delta Snapshot；
- Baseline 丢失；
- Snapshot 过期；
- Spawn/Update/Remove；
- Changed Mask；
- 带宽预算；
- 饥饿保护。

### AOI

- 同格查询；
- 邻格查询；
- 跨格；
- Enter/Stay/Leave；
- 边界滞后；
- 阵营过滤。

### Lag Compensation

- 精确 Tick 命中；
- 两帧间插值；
- 超出回溯窗口；
- 未来 Tick；
- 重复射击；
- 移动目标 Ground Truth。

## 19.2 跨语言协议测试

在 `tests/protocol_vectors` 保存固定二进制测试向量：

```text
input_bundle_v1.bin
snapshot_full_v1.bin
snapshot_delta_v1.bin
connect_accept_v1.bin
```

要求：

- C++ 编码 → C# 解码通过；
- C# 编码 → C++ 解码通过；
- 两端对字段值解释完全一致。

## 19.3 集成测试

### Case A：基本连接

- 服务端启动；
- 两客户端连接；
- 分配不同 EntityId；
- 客户端断开后服务端释放实体。

### Case B：权威移动

- 客户端持续向右移动；
- 服务端位置单调变化；
- 其他客户端看到远端移动；
- 客户端不能通过伪造位置直接瞬移。

### Case C：弱网预测

```text
RTT 100ms
Jitter 20ms
Loss 3%
```

验证：

- 本地输入仍立即响应；
- 服务端状态最终收敛；
- 无无限重放；
- 无持续增长的预测误差。

### Case D：Baseline 恢复

- 人为丢弃若干 Snapshot；
- 服务端发现 Baseline 不可用；
- 发送全量关键帧；
- 客户端恢复正确状态。

### Case E：AOI

- 玩家跨越 Enter/Exit 半径；
- Spawn/Leave 只发生一次；
- 边界附近不连续抖动。

### Case F：延迟补偿

- 目标沿已知轨迹移动；
- 在不同 RTT 下射击；
- 对比无回溯和回溯结果；
- 输出命中一致率。

## 19.4 长时间测试

至少运行：

```text
30 分钟功能稳定性测试
2 小时长时间压测
```

检查：

- 进程崩溃；
- 内存持续增长；
- 句柄泄漏；
- Tick P99 恶化；
- 连接无法回收；
- Snapshot History 无界增长。

---

# 20. Benchmark 设计

## 20.1 状态复制对比

依次开启：

1. Full Snapshot；
2. Delta Snapshot；
3. Delta + Quantization；
4. Delta + Quantization + AOI；
5. Delta + Quantization + AOI + Bandwidth Budget。

输出：

- 每客户端 KB/s；
- Snapshot 平均字节；
- 编码 P50/P95/P99；
- Baseline 命中率；
- Full Snapshot 比例。

## 20.2 AOI 扩展性

实体数量：

```text
50 / 100 / 200 / 500 / 1000 / 2000
```

客户端数量：

```text
10 / 20 / 50 / 100 / 200
```

对比：

- 全场遍历；
- Uniform Grid。

## 20.3 网络劣化矩阵

```text
RTT：20 / 80 / 150 / 250ms
Jitter：0 / 10 / 30 / 50ms
Loss：0 / 1% / 3% / 5%
Reorder：0 / 1%
```

记录：

- 预测误差；
- 校正次数；
- 重放 Tick；
- Snapshot 欠载；
- 输入确认延迟；
- 可靠消息重传率。

## 20.4 延迟补偿对比

对比：

- 无延迟补偿；
- 仅按 RTT 回溯；
- Tick 映射 + 历史插值；
- 不同最大回溯窗口。

记录：

- Ground Truth 一致率；
- 错误命中率；
- 漏判率；
- 平均回溯时间；
- 单次回溯检测耗时。

## 20.5 结果表达原则

- 不提前编造百分比；
- 所有性能数据附硬件和测试参数；
- 同一张图只改变一个核心变量；
- 同时展示平均值和 P95/P99；
- 优先展示相对改善，而不是只展示绝对数字。

## 20.6 求职展示测试优先级

为了更快形成可展示成果，Benchmark 优先级按下面顺序执行：

```text
第一优先级：
Full Snapshot vs Delta Snapshot 带宽对比
AOI 开启/关闭带宽对比
100ms RTT 下预测校正效果

第二优先级：
50/100/200 Bot Tick P95/P99
不同实体数量下 AOI 查询耗时
不同丢包率下 Snapshot Buffer 欠载次数

第三优先级：
延迟补偿命中一致率
可靠通道重传率
长时间 2 小时稳定性报告
```

第一优先级做完，项目就具备简历展示基础；第二优先级做完，项目能支撑面试深挖；第三优先级做完，项目会明显区别于普通网络 Demo。

---


---

# 21. 开发里程碑

## M0：仓库与构建基线

### 任务

- 创建目录；
- 配置 Linux CMakePresets；
- 配置 vcpkg Manifest；
- 添加 GTest；
- 添加 GCC/Clang 编译警告；
- 添加 ASan/UBSan 选项；
- 创建 Linux CI；
- 创建 `zephyr_server` 空程序。

### 验收

```bash
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug
```

全部成功。

---

## M1：UDP 与协议最小闭环

### 任务

- SocketRuntime / SocketHandle；
- Endpoint；
- 非阻塞 UDP Socket；
- `poll` 轮询；
- ByteWriter/Reader；
- PacketHeader；
- ConnectRequest/Accept；
- C++ Test Client；
- 包长度和版本校验。

### 验收

- 客户端连接服务器；
- 双向发送 Ping/Pong；
- 输出 RTT；
- 错误包不会导致崩溃；
- 序列号和 ACK 测试通过。

---

## M2：权威移动与全量快照

### 任务

- 固定 Tick；
- World 与玩家实体；
- InputBundle；
- 输入去重与缓冲；
- 简单移动；
- Full Snapshot；
- C++ Test Client 解码。

### 验收

- 两个 C++ 客户端可以移动；
- 服务端是唯一权威位置来源；
- 20Hz 全量快照稳定发送；
- 运行 10 分钟无崩溃。

---

## M3：Unity Space Shooter 接入

### 任务

- C# ByteReader/Writer；
- C# UDP Transport；
- Unity Connection；
- InputSender；
- SnapshotReceiver；
- EntityViewRegistry；
- Debug Overlay；
- Windows Unity 到 WSL2 服务端的连接说明。

### 验收

- 两个 Unity 客户端连接同一 C++ 服务端；
- 可以看到彼此移动；
- 断开和重连可用；
- C++/C# 协议测试向量通过。

---

## M4：预测、校正与插值

### 任务

- 本地 Input History；
- Local Prediction；
- Snapshot 中返回确认输入；
- Reconcile + Replay；
- 视觉平滑修正；
- 远端 Snapshot Buffer；
- 插值和有限外推。

### 验收

- 100ms RTT 下本地移动立即响应；
- 服务端校正后最终收敛；
- 远端移动无明显逐包跳变；
- Overlay 显示误差和重放次数。

---

## M5：Delta Snapshot 与可靠控制消息

### 任务

- Snapshot ID；
- Snapshot ACK；
- Snapshot History；
- Baseline；
- Changed Mask；
- Quantization；
- 周期性关键帧；
- Reliable Ordered 控制通道。

### 验收

- Delta 能正确恢复完整状态；
- 丢失 Baseline 后自动恢复；
- 全量与 Delta 带宽对比可输出；
- Spawn/Remove 不因丢包永久缺失。

---

## M6：AOI 与带宽预算

### 任务

- Uniform Grid；
- 跨格更新；
- Enter/Stay/Leave；
- 边界滞后；
- Replication Priority；
- Bandwidth Budget；
- 饥饿保护。

### 验收

- 大量远端实体不再发送给无关客户端；
- 边界不抖动；
- 预算不足时优先发送关键实体；
- 输出 AOI 前后 CPU 和带宽对比。

---

## M7：射击与延迟补偿

### 任务

- FireCommand；
- 武器冷却与弹药；
- 历史状态环形缓冲；
- TickMapper；
- 历史插值；
- 射线检测；
- Ground Truth 测试。

### 验收

- 客户端不能直接提交命中；
- 服务端在历史状态中判定；
- 超出窗口的请求被拒绝或截断；
- 输出不同 RTT 下的命中对比。

---

## M8：Bot、压测与报告

### 任务

- 多虚拟 Bot；
- 应用层网络劣化模拟；
- 可选 `tc netem` 对照测试；
- CSV 指标；
- 自动化运行脚本；
- Python 报告生成；
- 长时间稳定性测试。

### 验收

- 一条命令启动压测；
- 报告包含 Linux/WSL2 环境和参数；
- 输出 Tick、带宽、AOI 和延迟补偿图；
- 结果可重复。

---

## M9：Boss Room Slice

### 任务

- 提取精简玩法；
- 替换 NGO 网络职责；
- 技能事件；
- 近战/远程命中；
- 冷却、伤害、死亡；
- 演示场景。

### 验收

- 同一 ZephyrSync 服务端可支持第二种玩法；
- 证明框架不绑定 Space Shooter；
- 完成最终演示视频。

# 22. 建议时间安排

## 第一阶段：可运行 MVP，约 10～14 个有效开发日

| 时间 | 内容 |
|---|---|
| Day 1 | M0：仓库、CMake、vcpkg、测试框架 |
| Day 2～3 | M1：Linux Socket、PacketHeader、Ping/Pong |
| Day 4～6 | M2：固定 Tick、输入、权威移动、Full Snapshot |
| Day 7～9 | M3：Unity C# SDK 与 Space Shooter |
| Day 10～12 | M4：预测、校正、远端插值 |
| Day 13～14 | 修复、文档、演示闭环 |

## 第二阶段：核心同步能力，约 8～12 个有效开发日

| 时间 | 内容 |
|---|---|
| 3～5 天 | M5：Delta、Baseline、量化、可靠控制 |
| 3～4 天 | M6：AOI、预算、优先级 |
| 2～3 天 | 阶段测试和性能对比 |

## 第三阶段：高级能力与求职展示，约 7～10 个有效开发日

| 时间 | 内容 |
|---|---|
| 3～4 天 | M7：延迟补偿 |
| 3～4 天 | M8：Bot、弱网、指标、报告 |
| 2～3 天 | M9：Boss Room Slice 与视频 |

总计约 25～36 个有效开发日。不要为了赶时间同时开发所有模块。

---

# 23. 第一天开工清单

## 23.1 确认当前路径

```bash
cd ~/zz/cpp/project/ZephyrSync
pwd
uname -a
```

建议源码位于 Linux 文件系统内，而不是 `/mnt/c/...`。

## 23.2 创建仓库

如果还没有初始化 Git：

```bash
cd ~/zz/cpp/project/ZephyrSync
git init
```

## 23.3 创建第一批目录

```bash
mkdir -p \
  cmake \
  core/base \
  core/platform/linux \
  core/transport \
  core/protocol \
  apps/zephyr_server \
  apps/zephyr_test_client \
  tests/unit
```

## 23.4 第一批文件

```text
CMakeLists.txt
CMakePresets.json
vcpkg.json
core/CMakeLists.txt
core/base/types.hpp
core/base/sequence.hpp
core/platform/linux/socket_runtime.hpp
core/platform/linux/socket_runtime.cpp
core/platform/linux/socket_error.hpp
core/platform/linux/socket_error.cpp
core/transport/endpoint.hpp
core/transport/udp_socket.hpp
core/transport/udp_socket.cpp
core/protocol/byte_writer.hpp
core/protocol/byte_reader.hpp
apps/zephyr_server/main.cpp
apps/zephyr_test_client/main.cpp
tests/unit/sequence_tests.cpp
tests/unit/byte_stream_tests.cpp
```

## 23.5 第一天推荐命令

配置：

```bash
cmake --preset linux-gcc-debug
```

构建：

```bash
cmake --build --preset linux-gcc-debug
```

测试：

```bash
ctest --preset linux-gcc-debug
```

运行空服务端：

```bash
./out/build/linux-gcc-debug/apps/zephyr_server/zephyr_server --host 0.0.0.0 --port 27020
```

查看 UDP 端口：

```bash
ss -lunp | grep 27020
```

抓包：

```bash
sudo tcpdump -i any udp port 27020 -nn
```

## 23.6 第一天完成标准

当天结束前只要求：

- Debug 和 RelWithDebInfo 均可编译；
- GTest 可运行；
- SocketHandle RAII 测试通过；
- ByteWriter/Reader 可读写整数；
- Sequence Wrap 测试通过；
- Server 能绑定 `127.0.0.1:27020` 或 `0.0.0.0:27020`；
- README 写清楚 Linux/WSL2 构建命令。

不要在第一天开始预测、AOI 或延迟补偿。

# 24. Git 与分支策略

个人项目不需要复杂 Git Flow。

```text
main                 始终保持可构建
feature/transport    传输层
feature/protocol     协议层
feature/simulation   模拟层
feature/unity-sdk    Unity SDK
feature/replication  状态复制
feature/aoi          AOI
feature/lag-comp     延迟补偿
```

提交信息示例：

```text
feat(protocol): add packet header codec
fix(transport): handle sequence wrap in ack tracker
test(replication): cover missing baseline recovery
docs(unity): document prediction integration
perf(aoi): reduce temporary allocations in grid query
```

每个里程碑完成后打 Tag：

```text
v0.1-udp-loopback
v0.2-authoritative-movement
v0.3-unity-prediction
v0.4-delta-aoi
v0.5-lag-compensation
v1.0-portfolio-release
```

---

# 25. CI 建议

Linux CI 至少执行：

```text
Configure
Build Debug
Run Unit Tests
Build RelWithDebInfo
Run Integration Smoke Test
```

GitHub Actions 初始目标：

```yaml
name: linux-ci

on:
  push:
  pull_request:

jobs:
  build:
    runs-on: ubuntu-24.04

    steps:
      - uses: actions/checkout@v4

      - name: Install tools
        run: |
          sudo apt update
          sudo apt install -y ninja-build g++ clang cmake

      - name: Configure
        run: cmake --preset linux-gcc-debug

      - name: Build
        run: cmake --build --preset linux-gcc-debug

      - name: Test
        run: ctest --preset linux-gcc-debug
```

后续增加：

- 协议测试向量；
- AddressSanitizer 构建；
- UndefinedBehaviorSanitizer 构建；
- Clang-Format 检查；
- Benchmark 不作为每次提交的阻塞项；
- Unity 测试可在项目稳定后单独配置。

# 26. 安全与健壮性检查

服务器必须检查：

- Magic；
- 协议版本；
- Session ID；
- Endpoint 与 Session 的绑定；
- Payload 长度；
- Message 数量；
- Message Body 长度；
- 实体数量上限；
- 输入值范围；
- 输入频率；
- 射击频率；
- 重复序列号；
- 过旧或未来 Tick；
- Snapshot ACK 是否合理。

默认上限示例：

```text
单 UDP 包：1200 bytes
单包 MessageFrame：32
单 Snapshot 实体：512
单客户端输入：120 commands/s
单客户端待确认可靠消息：256
协议错误阈值：10 次/10 秒
```

所有上限应集中在 `protocol_constants.hpp`，禁止散落魔法数字。

---

# 27. 常见风险与规避

## 27.1 一开始实现完整可靠 UDP

风险：大量时间耗费在重传、拥塞、分片和边界条件，核心同步迟迟无法展示。

规避：

- 先完成不可靠输入和快照；
- 关键控制消息先重复发送；
- 闭环稳定后再实现 Reliable Ordered。

## 27.2 同时调试 C++、C#、位流和 Delta

风险：错误来源无法定位。

规避顺序：

```text
C++ Byte 协议
→ C++ Client 闭环
→ C# Byte 协议
→ Unity 闭环
→ BitStream
→ Delta
```

## 27.3 使用 Unity 物理作为服务端逻辑

风险：C++ 和 Unity 物理结果不一致，预测无法稳定。

规避：使用自定义简单运动和碰撞模型，Unity 物理仅用于表现或辅助。

## 27.4 直接升级旧 Space Shooter 工程

风险：老 API、输入系统、材质和包版本错误。

规避：在目标 Unity 版本中新建干净工程，只迁移资源和必要玩法。

## 27.5 完整迁移 Boss Room

风险：Lobby、Relay、Authentication、NGO 和玩法系统占用大量时间。

规避：只做 Boss Room Slice，不迁移完整在线服务链路。

## 27.6 Linux 工具链或依赖版本不一致

风险：本机 GCC/Clang、CMake、vcpkg 版本不一致，导致 CI 能过但本地不过，或本地能过但换机器失败。

规避：

- CMake 版本固定为 3.28+；
- vcpkg 使用 Manifest Mode，并在稳定后添加 `builtin-baseline`；
- README 记录 `gcc --version`、`clang++ --version`、`cmake --version`；
- 性能报告记录 CMake preset 和编译器；
- Debug/Release/ASan 分离不同 build 目录；
- 不混用系统包和 vcpkg 包的同一依赖；
- 不把 WSL2 `/mnt/c` 路径作为默认构建路径。

## 27.7 快照历史无界增长

风险：长时间运行内存增长。

规避：Ring Buffer + 时间上限 + 容量上限。

## 27.8 过早多线程

风险：网络问题、生命周期问题和竞态交织。

规避：先测量单线程；只并行化有数据证明的热点。

---

# 28. 完成定义 Definition of Done

一个功能只有满足以下条件才算完成：

- 核心代码已实现；
- 有至少一个正常路径测试；
- 有至少一个错误或边界测试；
- 不产生新的编译警告；
- Debug 和 RelWithDebInfo 均可构建；
- 关键指标已接入；
- 文档已更新；
- 能通过本地演示或自动测试验证；
- 没有未说明的硬编码协议字段。

---

# 29. 最终展示内容

项目仓库至少包含：

- 一页清晰 README；
- 架构图；
- 协议字段文档；
- Unity 接入文档；
- 一键启动脚本；
- Headless Bot 压测命令；
- 全量与 Delta 带宽对比图；
- AOI 前后 CPU 与带宽对比图；
- 不同 RTT 下命中判定对比图；
- Unity Debug Overlay 截图；
- Wireshark 或 Packet Dump 截图；
- 关键模块单元测试；
- 2～3 分钟演示视频；
- 测试机器和参数说明。

演示视频建议顺序：

```text
0:00 架构和项目定位
0:20 两个 Unity 客户端连接 C++ 服务端
0:45 本地预测与远端插值
1:10 弱网参数和实时指标
1:35 AOI 与带宽变化
1:55 延迟补偿射击对比
2:20 Headless Bot 和性能报告
```

---

# 30. 简历描述模板

## 项目标题

**ZephyrSync｜C++20 Linux 权威服务器状态同步与延迟补偿框架**

## 项目描述

- 基于 C++20、Linux POSIX UDP Socket 和 CMake/vcpkg 构建输入驱动的权威服务器，实现固定 Tick 模拟、跨语言 Unity 客户端接入、本地预测校正和远端实体插值。
- 设计客户端独立 Baseline 的增量快照协议，通过字段变更掩码、定点量化、周期关键帧和丢失 Baseline 恢复机制降低状态同步开销。
- 基于 Uniform Grid 实现 AOI 兴趣管理、Enter/Stay/Leave 集合、边界滞后、实体优先级与带宽预算调度。
- 实现历史状态环形缓冲、客户端 Tick 映射和权威命中回溯，并在可控 RTT、抖动和丢包条件下评估判定一致性。
- 开发 C++ Headless Bot、网络劣化模拟器和 CSV 指标系统，统计 Tick P99、单客户端带宽、Baseline 命中率、预测校正和重传等指标。

所有并发量、百分比和性能改善数字必须等真实测试完成后填写。如果数据来自 WSL2，简历中要谨慎表达；更推荐用原生 Linux 或稳定云主机复测后再写性能数字。

# 31. 开发优先级总表

## P0：必须完成

- Linux 构建基线；
- POSIX UDP 收发；
- PacketHeader；
- InputBundle；
- 固定 Tick；
- 权威移动；
- Full Snapshot；
- Unity C# SDK；
- 本地预测；
- 服务端校正；
- 远端插值；
- 基础测试和指标；
- 最小 Headless Bot，用于生成第一版带宽和 Tick 数据。

## P1：核心加分项

- ACK/RTT；
- Delta Snapshot；
- Baseline 恢复；
- 量化；
- Reliable Ordered；
- AOI；
- 带宽预算；
- Headless Bot；
- 弱网测试；
- ASan/UBSan 稳定通过。

## P2：高级加分项

- 延迟补偿；
- Packet Inspector；
- Replay；
- Boss Room Slice；
- GameNetworkingSockets 对照后端；
- 自适应插值；
- epoll / asio / io_uring 网络层演进；
- 多线程编码或 AOI。

任何时候进度不足，优先保证 P0 完整闭环，不要用多个半成品模块替代一个可演示系统。

# 32. 官方参考资料

- Unity Boss Room 官方仓库：<https://github.com/Unity-Technologies/com.unity.multiplayer.samples.coop>
- Unity Boss Room 介绍：<https://unity.com/demos/small-scale-coop-sample>
- vcpkg Manifest Mode：<https://learn.microsoft.com/en-us/vcpkg/concepts/manifest-mode>
- vcpkg 与 CMake 集成：<https://learn.microsoft.com/en-us/vcpkg/users/buildsystems/cmake-integration>
- CMake Presets：<https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html>
- Linux socket 编程手册：`man socket`、`man udp`、`man recvfrom`、`man sendto`、`man poll`
- Linux tc-netem：`man tc-netem`
- GameNetworkingSockets 构建说明：<https://github.com/ValveSoftware/GameNetworkingSockets/blob/master/BUILDING.md>

# 33. 最终执行原则

1. **先跑通，再压缩。**
2. **先 C++ 闭环，再接 Unity。**
3. **先全量快照，再做 Delta。**
4. **先单线程正确，再依据指标优化。**
5. **先 Space Shooter，再做 Boss Room Slice。**
6. **先自研 UDP 核心，再考虑 GameNetworkingSockets。**
7. **客户端只提交输入和意图，最终状态永远由服务端决定。**
8. **每个性能结论都必须来自可重复测试。**

按照本文档推进，ZephyrSync 的第一目标不是堆叠功能，而是形成一条完整、正确、可测量的实时同步链路。

---

# 34. 对标开源项目查漏清单

本节用于检查 ZephyrSync 是否覆盖游戏服务端面试常见追问。不要把这些项目写成“二次开发来源”，只把它们当作行业参考。

## 34.1 对标 KBEngine

重点参考：

- Entity / Cell / Base 的概念拆分；
- 客户端接入流程；
- 服务端模块边界；
- MMO 场景中实体管理和状态同步的表达方式。

ZephyrSync 对应补强点：

- Entity 生命周期要写清楚：Create、Spawn、Update、LeaveInterest、Destroy；
- Connection 与 Entity 不能混为一体；
- 玩家断线后实体如何保留、隐藏或销毁，要在 Roadmap 中说明；
- 不实现 MMO 分布式架构，但要能解释未来如何拆分 Gateway 和 Battle Server。

## 34.2 对标 NoahGameFrame / 轻量 C++ 游戏服务器框架

重点参考：

- 模块化目录组织；
- 网络层、逻辑层、插件层的边界；
- 配置、日志、指标如何组织。

ZephyrSync 对应补强点：

- `core/` 不依赖 Unity；
- `sdk/csharp/` 只依赖协议文档；
- `apps/` 只组合模块，不写复杂业务逻辑；
- Benchmark 和 tests 作为一等公民存在，而不是最后补。

## 34.3 对标 skynet

重点参考：

- 服务/Actor 之间消息驱动；
- 网关、房间、场景的职责拆分；
- 单个服务尽量保持状态边界清晰。

ZephyrSync 对应补强点：

- 当前不实现 Actor 框架；
- 但 `TransportEvent`、`InputCommand`、`ServerEvent` 要保持消息边界清晰；
- 未来拆进程时优先拆 Transport Gateway，而不是先拆 World 内部逻辑。

## 34.4 不能遗漏的工程细节

| 检查项 | 是否进入 MVP | 说明 |
|---|---|---|
| 断线重连 | 部分进入 | MVP 至少支持断开清理，完整重连进 Roadmap |
| 房间管理 | 简化进入 | 只有一个默认房间，后续扩展 RoomId |
| 网关服 | 不进入 | 文档说明演进路径即可 |
| 跨服/跨进程通信 | 不进入 | 不要写进简历成果 |
| Redis / 数据库 | 不进入 | 与实时战斗同步主线无关 |
| 内存池 | 可选进入 | 如果热路径分配明显，再补对象池 |
| 无锁队列 | 可选进入 | 多线程阶段再做，不提前复杂化 |
| Replay | 可选进入 | 对调试和演示有帮助，但优先级低于指标 |
| Packet Dump | 建议进入 | 面试展示价值高，成本低 |

---

# 35. 面试深挖答题索引

## 35.1 为什么不用帧同步

可答：

```text
帧同步适合输入一致、模拟确定性强、玩家数量较少的游戏，例如 RTS、格斗或部分 MOBA。
ZephyrSync 面向动作/射击和 Unity 客户端场景，客户端物理和浮点计算很难保证跨平台确定性。
所以我选择权威服务器状态同步：客户端只上传输入，服务端模拟并下发快照，客户端通过预测和插值隐藏延迟。
```

## 35.2 为什么不用 Protobuf 做 Snapshot

可答：

```text
Snapshot 是高频链路，20Hz 甚至更高，字段数量固定且需要量化、bit mask 和带宽预算。
自定义二进制协议可以精确控制字段位数、MTU、Delta 变更掩码和热路径分配。
Protobuf 更适合低频配置、登录或业务消息，不适合核心状态复制热路径。
```

## 35.3 AOI 为什么不是 O(1)

可答：

```text
Uniform Grid 不是严格 O(1)，更准确是 O(P × (C + K))。
C 是固定查询格子数，K 是附近候选实体数。
在实体均匀分布、视野半径固定的情况下，K 远小于全场实体 E，所以相比 O(P × E) 的全场遍历能明显降低查询和同步成本。
```

## 35.4 延迟补偿是不是允许客户端作弊

可答：

```text
不是。客户端只提交射击意图、输入序号和时间信息，不能提交命中目标和伤害。
服务端根据 RTT 和 Tick 映射选择有限窗口内的历史状态，在服务端保存的历史碰撞体上做命中检测。
同时限制最大回溯时间、射速、弹药、重复 shot_sequence 和瞄准角突变，最终伤害仍由服务端结算。
```

## 35.5 单线程服务器是不是不够高并发

可答：

```text
第一版单线程是为了保证 Tick 顺序、同步正确性和调试可复现。
Linux 下我先使用非阻塞 UDP + poll 跑通链路，通过 Bot 压测记录 Tick P95/P99、编码耗时和 AOI 耗时。
如果数据证明瓶颈在网络收发，再演进到 epoll、网络线程或 asio；如果瓶颈在快照编码或 AOI，再拆编码任务或 AOI 任务。
游戏战斗服务器不能为了并发提前引入复杂竞态，先正确、可测，再按指标优化。
```

## 35.6 Boss Room 为什么只做 Slice

可答：

```text
Boss Room 的 Lobby、Relay、Authentication 和完整 NGO 链路不是 ZephyrSync 的核心。
我只抽取房间战斗、角色移动、技能事件、冷却、伤害和死亡，用它验证框架是否能接入第二种玩法。
这样既能证明通用性，又不会把时间浪费在和状态同步无关的业务系统上。
```

---

# 36. 最终一句话执行主线

ZephyrSync 的开发顺序必须围绕下面这条线推进：

```text
权威输入闭环
→ 全量快照
→ Unity 可视化
→ 本地预测与远端插值
→ Delta 与量化
→ AOI 与带宽预算
→ Bot 压测
→ 延迟补偿
→ Boss Room Slice
→ 简历数据与演示视频
```

不要为了“看起来高级”优先做分布式、Redis、数据库、完整可靠 UDP 或复杂 epoll / io_uring。游戏服务端岗位最关心的是：你是否真正理解实时战斗同步链路，并能用数据证明它有效。

