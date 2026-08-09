# Lag Compensation / Combat 上下文

## 核心原则

客户端只提交射击意图，不提交命中目标和伤害结果。服务端在历史状态中执行权威命中判定。

## 历史状态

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

按 60Hz 计算至少保存 16 个 Tick，实际建议保存 32 个 Tick。

## FireCommand

```text
input_sequence      uint16
client_tick         uint32
weapon_id           uint16
aim_angle           uint16
shot_sequence       uint16
```

客户端不能提交：

- target_entity_id 作为最终命中依据；
- hit_result；
- damage；
- target_position；
- 任意当前世界修正。

## Tick 映射

服务端通过 Ping/Pong、RTT 和输入到达时间估算：

```text
client_tick ↔ estimated_server_tick
```

计算目标回溯 Tick 时考虑：

- RTT；
- 客户端 Tick 与服务器 Tick 偏移；
- 命令到达时服务器 Tick；
- 最大回溯窗口；
- 不允许未来 Tick。

## 命中流程

1. 校验武器、冷却、弹药和射速；
2. 校验 `shot_sequence` 未重复；
3. 估算历史 Tick；
4. 限制到允许回溯窗口；
5. 查询相关目标历史状态；
6. 在前后历史帧之间插值；
7. 执行射线或圆形检测；
8. 在当前世界结算伤害；
9. 记录回溯 Tick、命中结果和耗时指标。

不要把当前世界整体回滚再恢复。MVP 优先在临时历史碰撞集合中检测，减少状态污染。

## 安全限制

- 不接受未来时间；
- 不接受超过窗口的旧射击；
- 不接受重复射击序号；
- 限制单位时间射击命令数；
- 校验武器射速和弹药；
- 限制相邻输入瞄准角突变；
- 最终伤害始终由服务端结算。

## 指标

记录：

- 回溯请求数；
- 平均回溯 Tick；
- 回溯被截断次数；
- 命中 / 未命中；
- 错误命中率；
- 漏判率；
- 单次历史检测耗时；
- 不同 RTT 下的 Ground Truth 一致率。

## 面试表达

```text
延迟补偿不是相信客户端，而是服务端根据有限窗口内的历史碰撞状态重新评估客户端当时的射击意图。
客户端不能提交命中和伤害，服务端只接受输入、时间和射击方向，并且会限制窗口、射速、弹药和重复序号。
```
