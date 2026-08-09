# Linux / WSL2 开发环境上下文

## 当前目标环境

```text
OS: Linux / WSL2
Kernel: 6.6.87.2-microsoft-standard-WSL2
Arch: x86_64
Compiler: GCC 13+ 或 Clang 18+
Build: CMake 3.28+ + Ninja
Dependency: vcpkg Manifest Mode
C++ Standard: C++20
```

## 推荐目录

```bash
~/zz/cpp/project/ZephyrSync
~/zz/cpp/project/vcpkg
~/zz/unity/UnitySpaceShooter
~/zz/unity/BossRoomSlice
```

避免：

- 中文路径；
- Windows 盘 `/mnt/c/...` 作为高频构建目录；
- 空格过多的路径；
- OneDrive 同步目录。

## 必装工具

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  clang lldb lld \
  cmake ninja-build \
  git git-lfs \
  pkg-config \
  python3 python3-venv python3-pip \
  gdb valgrind \
  tcpdump tshark \
  linux-tools-common
```

vcpkg：

```bash
cd ~/zz/cpp/project
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh
export VCPKG_ROOT="$HOME/zz/cpp/project/vcpkg"
```

建议写入 `~/.bashrc`：

```bash
export VCPKG_ROOT="$HOME/zz/cpp/project/vcpkg"
export PATH="$VCPKG_ROOT:$PATH"
```

## CMake Preset 主线

推荐 preset 名：

```text
linux-gcc-debug
linux-gcc-release
linux-clang-debug
linux-asan
linux-ubsan
```

构建命令：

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

## WSL2 UDP 注意事项

- Unity 如果在 Windows 端运行，连接 WSL2 服务端时优先测试 `127.0.0.1:27020`。
- 若 localhost 转发异常，用 `ip addr show eth0` 查看 WSL2 IP。
- 服务端绑定开发阶段可用 `0.0.0.0:27020`。
- 抓包优先用 `tcpdump` 或 Wireshark 监听 WSL 虚拟网卡。

服务端启动示例：

```bash
./out/build/linux-gcc-debug/apps/zephyr_server/zephyr_server --host 0.0.0.0 --port 27020
```

抓包示例：

```bash
sudo tcpdump -i any udp port 27020 -vv
```

## 禁止主线使用

- Winsock2；
- `WSAStartup` / `WSAPoll`；
- MSVC-only 编译参数；
- `.exe` 作为文档主线；
- PowerShell 脚本作为唯一入口；
- Windows 路径 `D:\Dev\...` 作为默认目录。
