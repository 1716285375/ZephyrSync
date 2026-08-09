# Roadmap / Milestones 上下文

## M0：仓库与构建基线

任务：

- 创建目录；
- 配置 CMakePresets；
- 配置 vcpkg Manifest；
- 添加 GTest；
- 添加编译警告；
- 创建 `zephyr_server` 空程序。

验收：

```bash
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug --output-on-failure
```

## M1：UDP 与协议最小闭环

任务：

- POSIX UdpSocket；
- Endpoint；
- 非阻塞 socket；
- ByteWriter / ByteReader；
- PacketHeader；
- ConnectRequest / Accept；
- C++ Test Client；
- 包长度和版本校验。

验收：

- 客户端连接服务器；
- 双向 Ping / Pong；
- 输出 RTT；
- 错误包不会崩溃；
- 序列号和 ACK 测试通过。

## M2：权威移动与全量快照

任务：

- 固定 Tick；
- World 与玩家实体；
- InputBundle；
- 输入去重与缓冲；
- 简单移动；
- Full Snapshot；
- C++ Test Client 解码。

验收：

- 两个 C++ 客户端可以移动；
- 服务端是唯一权威位置来源；
- 20Hz 全量快照稳定发送；
- 运行 10 分钟无崩溃。

## M3：Unity Space Shooter 接入

任务：

- C# ByteReader / Writer；
- C# UDP Transport；
- Unity Connection；
- InputSender；
- SnapshotReceiver；
- EntityViewRegistry；
- Debug Overlay。

验收：

- 两个 Unity 客户端连接同一 C++ 服务端；
- 可以看到彼此移动；
- 断开和重连可用；
- C++ / C# 协议测试向量通过。

## M4：预测、校正与插值

任务：

- Input History；
- Local Prediction；
- Snapshot 返回确认输入；
- Reconcile + Replay；
- 视觉平滑修正；
- Snapshot Buffer；
- 插值和有限外推。

验收：

- 100ms RTT 下本地移动立即响应；
- 服务端校正后最终收敛；
- 远端移动无明显逐包跳变；
- Overlay 显示误差和重放次数。

## M5：Delta Snapshot 与可靠控制消息

任务：Snapshot ID、ACK、History、Baseline、Changed Mask、Quantization、周期关键帧、Reliable Ordered。

## M6：AOI 与带宽预算

任务：Uniform Grid、跨格更新、Enter/Stay/Leave、边界滞后、Priority、Bandwidth Budget、饥饿保护。

## M7：射击与延迟补偿

任务：FireCommand、冷却、弹药、历史状态环形缓冲、TickMapper、历史插值、射线检测、Ground Truth 测试。

## M8：Bot、压测与报告

任务：多虚拟 Bot、网络劣化模拟、CSV 指标、自动化脚本、Python 报告、长时间稳定性测试。

## M9：Boss Room Slice

任务：提取精简玩法，替换网络职责，实现技能事件、冷却、伤害、死亡和演示场景。
