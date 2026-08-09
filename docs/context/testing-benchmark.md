# Testing / Benchmark / Metrics 上下文

## 单元测试重点

### Base

- `sequence_more_recent` 普通情况；
- 序列号回绕；
- Ring Buffer 覆盖；
- 固定 Tick 时间换算。

### Protocol

- ByteWriter / ByteReader round trip；
- Buffer 不足；
- 非法长度；
- 未知消息；
- 量化边界；
- C++ / C# 测试向量。

### Transport

- ACK bitfield；
- 重复包；
- 乱序包；
- 丢包；
- RTT 样本；
- 连接超时。

### Replication

- Full Snapshot；
- Delta Snapshot；
- Baseline 丢失；
- Spawn / Update / Remove；
- Changed Mask；
- 带宽预算；
- 饥饿保护。

### AOI

- 同格查询；
- 邻格查询；
- 跨格；
- Enter / Stay / Leave；
- 边界滞后；
- 阵营过滤。

### Lag Compensation

- 精确 Tick 命中；
- 两帧间插值；
- 超出回溯窗口；
- 未来 Tick；
- 重复射击；
- 移动目标 Ground Truth。

## Linux 测试命令

```bash
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug --output-on-failure
```

ASan：

```bash
cmake --preset linux-asan
cmake --build --preset linux-asan
ctest --preset linux-asan --output-on-failure
```

Valgrind 可用于长测排查，但热路径压测不要只依赖 Valgrind 数据。

## Headless Bot

目标：用单个 C++ 进程模拟多个虚拟客户端，不启动 Unity 窗口。

Bot 行为：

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

命令示例：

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

## CSV 输出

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

必须记录：

- CPU 型号；
- 内存；
- Linux / WSL2 版本；
- 编译器版本；
- 构建配置；
- Git Commit；
- 客户端数量；
- 实体数量；
- 网络参数；
- 运行时长。

## 求职版最低硬指标

| 指标 | 目的 |
|---|---|
| Bot 客户端数量 | 证明不是两个客户端玩具 Demo |
| Tick Duration P95/P99 | 证明服务端逻辑帧稳定 |
| 单客户端下行 KB/s | 证明带宽可控 |
| Full vs Delta Snapshot 平均大小 | 证明增量编码有效 |
| AOI 前后可见实体数和带宽 | 证明兴趣管理有效 |
| 预测误差平均值和最大值 | 证明预测能收敛 |
| 不同 RTT 下命中一致率 | 证明延迟补偿有可测收益 |
| 2 小时压测内存曲线 | 证明资源没有明显泄漏 |

## Benchmark 优先级

第一优先级：

```text
Full Snapshot vs Delta Snapshot 带宽对比
AOI 开启/关闭带宽对比
100ms RTT 下预测校正效果
```

第二优先级：

```text
50 / 100 / 200 Bot Tick P95/P99
不同实体数量下 AOI 查询耗时
不同丢包率下 Snapshot Buffer 欠载次数
```

第三优先级：

```text
延迟补偿命中一致率
可靠通道重传率
2 小时稳定性报告
```
