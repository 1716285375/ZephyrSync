# Unity C# SDK 上下文

## 原则

Unity 客户端通过 **C# UDP SDK** 连接 C++ 服务端，不调用 C++ DLL。

原因：

- 避免 ABI、P/Invoke、x86/x64、IL2CPP 差异；
- 避免 DLL 传递依赖问题；
- 更贴近真实游戏客户端与服务端网络分离模式；
- C++ 与 C# 只共享协议文档和测试向量。

## SDK 目录

```text
sdk/csharp/com.jiezcode.zephyrsync/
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

## 线程模型

推荐：

- 网络线程负责 `ReceiveFrom`；
- 收到的数据进入线程安全队列；
- Unity 主线程在 `Update` 中取出并解码；
- Transform、GameObject、UI 只能在 Unity 主线程更新；
- 发送可从主线程排队，由网络线程实际发送。

第一版允许少量分配，协议稳定后再优化：

- `ArrayPool<byte>`；
- 缓冲区池；
- 无分配解析；
- 批处理消息。

## Unity 固定 Tick

不要直接用不同帧率的 `Update` 推进预测。SDK 应维护 60Hz 固定模拟步长，或严格使用 `FixedUpdate`。

推荐：

```text
输入采样：每渲染帧
预测模拟：60Hz 固定步长
网络发送：60Hz，可聚合输入
远端渲染：每渲染帧插值
```

## Space Shooter 接入

保留：

- 场景；
- 飞船、陨石资源；
- 摄像机；
- 动画、音效、UI；
- 对象池和视觉效果。

替换：

- 本地 Transform 作为网络真值；
- 客户端伤害结算；
- 客户端命中判定；
- 原有多人网络组件。

新增：

```text
ZephyrBootstrap
LocalPlayerInput
LocalPredictionController
RemoteEntityPresenter
ProjectilePresenter
NetworkDebugOverlay
```

## Debug Overlay

显示：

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

这是演示视频和面试讲解的重要素材。

## Boss Room Slice

不要完整迁移 Boss Room。只抽取：

- 一个房间；
- 两种角色；
- 一个近战技能；
- 一个远程技能；
- 冷却、伤害、死亡；
- 少量敌人或玩家目标。

目标是证明 ZephyrSync 不绑定 Space Shooter，而不是重写 Boss Room 的全部在线服务链路。
