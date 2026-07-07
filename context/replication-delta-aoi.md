# Replication / Delta Snapshot / AOI 上下文

## 每客户端复制上下文

```cpp
struct ReplicationContext {
    std::uint16_t next_snapshot_id;
    std::uint16_t last_acked_snapshot;
    SnapshotHistory history;
    EntitySet visible_entities;
    BandwidthBudget budget;
};
```

## Baseline 选择

优先使用客户端确认且服务端仍保留的 Snapshot。

| 情况 | 行为 |
|---|---|
| Baseline 存在 | 发送 Delta |
| Baseline 已过期 | 发送全量关键帧 |
| 首次连接 | 发送全量关键帧 |
| 实体首次进入 AOI | 发送完整状态 |
| 协议校验失败 | 全量重同步或断开 |

## Snapshot History

建议：

```text
每客户端最近 64 个已发送快照
或最多保留 3 秒，以较小者为准
```

推荐保存已量化状态，确保 Delta 比较与线上表示一致。

## 周期关键帧

每 2 秒发送一次全量关键帧，用于：

- 防止长时间漂移；
- 恢复 Baseline 丢失；
- 简化问题定位。

## 带宽预算

```text
默认目标下行预算：64 KB/s / client
单包上限：1200 bytes
```

预算不足时，按实体优先级发送，低优先级实体延迟。

## 优先级评分

```text
priority =
    base_priority
  + distance_weight
  + threat_weight
  + changed_recently_weight
  + starvation_age_weight
```

优先级示例：

```text
本地玩家关键状态
> 近距离敌对玩家
> 即将命中的弹体
> 近距离普通玩家
> NPC
> 远距离非关键实体
> 装饰实体
```

## AOI：Uniform Grid

MVP 选择 Uniform Grid，也就是九宫格 AOI 的工程化版本。

默认参数：

```text
Cell Size：10m × 10m
Enter Radius：20m
Exit Radius：24m
AOI Update Rate：20Hz
```

实体记录：

```cpp
struct SpatialEntry {
    EntityId entity_id;
    CellCoord cell;
    Vector2 position;
    std::uint32_t category_mask;
};
```

## AOI 更新流程

每个 AOI 更新 Tick：

1. 检查实体是否跨格；
2. 更新网格成员；
3. 为玩家查询邻近网格；
4. 精确距离判断；
5. 计算 Enter / Stay / Leave 集合；
6. 交给 Replication 生成 Spawn / Update / Remove。

## 边界滞后

```text
进入：distance <= 20m
保持：20m < distance <= 24m 且已经可见
离开：distance > 24m
```

防止实体在边界附近反复 Spawn/Leave。

## 复杂度表达

不要写成 `O(n²) → O(1)`。

准确表达：

```text
朴素遍历：O(P × E)
Uniform Grid：O(P × (C + K))
```

其中：

- `P`：玩家数量；
- `E`：总实体数量；
- `C`：查询网格数；
- `K`：附近候选实体数。

在视野半径固定、实体相对均匀时，`K << E`，因此能明显降低查询和同步成本。
