# Simulation：权威模拟上下文

## 核心原则

ZephyrSync 选择 **权威服务器状态同步**：客户端只上传输入和意图，服务端模拟世界并下发 Snapshot。

客户端不能提交：

- 位置；
- 血量；
- 命中结果；
- 伤害结果；
- EntityId；
- 任意权威状态。

## Tick 参数

```text
Simulation Tick: 60 Hz
Snapshot Rate: 20 Hz
History Rate: 60 Hz
```

即每 3 个模拟 Tick 生成一次网络快照。

## 主循环

```cpp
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

## 时间原则

- 使用 `std::chrono::steady_clock`；
- 模拟逻辑使用固定 `delta_time`；
- 不使用系统墙上时钟推进游戏；
- Tick 使用无符号整数；
- 网络时间只用于 RTT、日志和 Tick 映射。

## 输入缓冲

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
5. 按序进入缓冲；
6. 当前 Tick 缺失时短时间沿用最后有效输入；
7. 连续缺失超过阈值后使用零输入。

## 移动模型

第一版不要依赖 Unity Rigidbody / PhysX 作为权威依据。C++ 和 C# 使用同一套简单运动模型：

```text
方向输入归一化
速度朝目标速度加速
无输入时减速
位置 += 速度 × fixed_delta
简单圆形 / AABB 碰撞修正
```

建议参数：

```text
最大速度：8 m/s
加速度：30 m/s²
减速度：40 m/s²
玩家碰撞体：圆形，半径 0.45m
```

## 客户端预测与校正

客户端本地预测：

1. 采集输入；
2. 创建 InputCommand；
3. 保存未确认输入历史；
4. 立即执行相同移动逻辑；
5. 周期性发送最近输入。

收到 Snapshot 后：

1. 恢复本地玩家到服务端权威状态；
2. 删除已确认输入；
3. 重放剩余输入；
4. 计算预测误差；
5. 小误差忽略，中误差平滑，大误差立即修正逻辑状态。

误差策略：

```text
误差 < 0.05m：忽略
0.05m ≤ 误差 < 0.5m：视觉平滑修正
误差 ≥ 0.5m：立即纠正逻辑状态，视觉短时间追赶
```

## 远端插值

客户端为远端实体维护 Snapshot Buffer：

```text
[tick 100, state A]
[tick 103, state B]
[tick 106, state C]
```

渲染时间落后服务端约 100ms：

```text
render_tick = estimated_server_tick - interpolation_delay_ticks
```

规则：

- 位置线性插值；
- 旋转最短角插值；
- 离散状态在目标 Tick 切换；
- 短时间可外推；
- 超过最大外推则冻结或显示网络异常。
