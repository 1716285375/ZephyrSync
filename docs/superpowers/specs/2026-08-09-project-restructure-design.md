# ZephyrSync 项目结构重构设计

## 目标

将当前深度嵌套的 `core/<mod>/include/zephyr/<mod>/` 结构改为传统游戏后端扁平布局，
支持 Windows/Linux/macOS 多平台，采用 `.h/.cpp` 分离编译。

## 新结构

- `common/base/` — 基础类型 (Result, SequenceNumber, TimeTypes)
- `framework/platform/` — OS 抽象层 (socket, thread, file, time)
- `framework/net/` — 网络传输 (UDP, ACK/RTT, 弱网模拟)
- `framework/simulation/` — 权威模拟 (Tick, World, Entity)
- `framework/replication/` — 状态复制 (Snapshot, Delta, Quantization)
- `framework/aoi/` — 兴趣区域 (UniformGrid, InterestManager)
- `framework/combat/` — 战斗系统 (LagComp, HitDetection)
- `framework/metrics/` — 性能指标 (CSV, Stats)
- `protocol/binary/` — 二进制协议编解码
- `server/` / `robot/` / `client/` — 可执行程序
- `sdk/csharp/` — Unity C# SDK
- `test/` — 测试

## 分层依赖

单向依赖，禁止反向：common ← protocol ← framework ← server/robot/client

framework 内部：combat → aoi → replication → simulation → net → platform → common

## 命名规范

- Include: `#include "framework/net/udp_socket.h"` (2层)
- Namespace: `zephyr::net`, `zephyr::platform`, `zephyr::combat` 等
- 头文件: `#pragma once`
- 代码风格保持: PascalCase 类型, snake_case 函数, kPrefix 常量, trailing_ 成员
- 文件扩展名: `.h` / `.cpp`
