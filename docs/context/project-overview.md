# ZephyrSync 项目总览上下文

## 项目定位

ZephyrSync 是一个面向多人动作、射击与小规模在线战斗游戏的 **C++20 权威服务器状态同步框架**。

它不是：

- 通用后端中间件；
- 完整 MMO 引擎；
- 单纯 UDP 网络库；
- 改造某个开源游戏服务器的二次项目。

它要证明：

- 服务端权威 Tick 模拟；
- 客户端只上传输入；
- 服务端下发状态快照；
- Unity 客户端做本地预测、服务端校正和远端插值；
- AOI 和 Delta Snapshot 降低带宽；
- 延迟补偿在服务端历史状态中判定命中；
- Headless Bot 和指标系统能生成可复现压测数据。

## 一句话主线

```text
ZephyrSync 是一个面向动作/射击类游戏的 C++20 权威战斗同步框架，用可运行 Demo 和压测数据证明状态同步、AOI、预测校正与延迟补偿能力。
```

## 核心数据流

```text
Unity 客户端采集输入
  → UDP 发送 InputBundle
  → C++ 服务端固定 Tick 权威模拟
  → AOI 和状态复制
  → 服务端发送 Snapshot
  → Unity 本地预测校正 + 远端插值
  → Headless Bot 执行并发和弱网测试
  → 导出 CSV 指标与对比图
```

## 第一阶段非目标

不要优先实现：

- 登录、支付、商城、公会、好友；
- Redis、MySQL、数据库存档；
- 大型 MMO 分区和跨服；
- 商用 NAT 穿透、Relay 和全球加速；
- 完整反作弊系统；
- 完整 ECS 游戏引擎；
- 复杂物理同步；
- 语音、聊天、社交系统。

## 模块边界

```text
core/base              基础类型、时间、序列号、Result
core/platform/linux    Linux/WSL2 平台封装
core/transport         UDP、连接、ACK、RTT、网络劣化
core/protocol          PacketHeader、MessageFrame、Byte/Bit Reader Writer
core/simulation        固定 Tick、World、Input、Movement、Combat
core/replication       Snapshot、Delta、Quantization、Bandwidth Budget
core/aoi               Uniform Grid、Interest Set、Enter/Stay/Leave
core/lag_compensation  History Buffer、Tick Mapping、Hit Test
core/metrics           CSV、Trace、Benchmark 指标
sdk/csharp             Unity C# UDP SDK
apps                   zephyr_server、zephyr_test_client、zephyr_bot
```

## 开发顺序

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
