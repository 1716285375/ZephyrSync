# Debugging / Hotfix 上下文

## 目标

用于定位 ZephyrSync 的 Linux / WSL2 网络、协议、同步和压测问题。

## 基本排查顺序

1. 是否能构建；
2. 单元测试是否过；
3. 服务端是否绑定端口；
4. 客户端是否实际发包；
5. PacketHeader magic / version / length 是否正确；
6. session_id 和 endpoint 是否匹配；
7. ACK / sequence 是否回绕错误；
8. InputBundle 是否被服务端丢弃；
9. Snapshot 是否超 MTU；
10. Unity 是否在主线程更新对象。

## Linux 命令

查看端口：

```bash
ss -lunp | grep 27020
```

抓 UDP 包：

```bash
sudo tcpdump -i any udp port 27020 -vv -X
```

查看进程：

```bash
ps aux | grep zephyr_server
```

ASan：

```bash
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 ./out/build/linux-asan/apps/zephyr_server/zephyr_server
```

GDB：

```bash
gdb --args ./out/build/linux-gcc-debug/apps/zephyr_server/zephyr_server --port 27020
```

## 常见问题

### 1. Unity 连接不上 WSL2 服务端

检查：

- 服务端是否绑定 `0.0.0.0` 或 `127.0.0.1`；
- Unity 端 host 是否填 `127.0.0.1`；
- WSL2 localhost 转发是否正常；
- Windows 防火墙是否阻止 Unity；
- 使用 `tcpdump` 确认包是否进入 WSL2。

### 2. 服务端收到包但全部丢弃

优先检查：

- magic 是否 `0x5A53`；
- protocol_version 是否一致；
- payload_bytes 是否等于真实剩余长度；
- MessageFrame body_bytes 是否越界；
- C# ByteWriter 是否 Little Endian。

### 3. 移动预测一直抖动

检查：

- C++ 和 C# 的移动参数是否一致；
- 客户端是否使用固定 Tick；
- Unity 是否把 Rigidbody/PhysX 结果混入权威逻辑；
- last_processed_input 是否正确回传；
- 客户端是否删除已确认输入后只重放剩余输入。

### 4. Delta Snapshot 解码错乱

检查：

- Baseline 是否存在；
- 服务端和客户端是否使用相同量化状态比较；
- changed_mask 位定义是否一致；
- Spawn / Update / Remove 顺序是否固定；
- baseline_id 丢失时是否触发全量关键帧。

### 5. AOI 边界反复 Spawn/Leave

检查：

- Enter Radius 与 Exit Radius 是否不同；
- 之前是否已经在 visible set；
- Cell 更新与精确距离判断顺序；
- Leave 时是否只是离开兴趣范围而非实体销毁。
