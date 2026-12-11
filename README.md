# 大恒相机 ROS 2 节点

用 YAML 参数控制大恒（Daheng Imaging）USB3 工业相机：连续采集、Bayer 转 BGR、按间隔存图。

## 环境

- Ubuntu 22.04
- ROS 2 Humble
- OpenCV
- 大恒 Galaxy Linux SDK

## 目录结构

```
task_ws/src/
└── daheng_camera/
    ├── CMakeLists.txt
    ├── package.xml
    ├── include/daheng_camera/camera.hpp
    ├── src/camera.cpp
    ├── config/camera_params.yaml
    └── launch/camera.launch.py
```

## 程序流程

1. 读 YAML 五个参数（曝光、帧率、增益、存图间隔、存图目录）
2. 打开相机，把参数逐个下发（`GXSetEnum` / `GXSetFloat`）
3. 连续采集：`GXDQBuf` 取帧 → `memcpy` 拷出 → `GXQBuf` 归还
4. Bayer 格式转 BGR，每 N 帧存一张 PNG
5. Ctrl+C 退出前停流、关设备、释放 SDK

## 参数

| 参数 | 含义 | 默认 |
|------|------|------|
| `exposure_time` | 曝光时间（微秒） | 1000.0 |
| `fps` | 采集帧率 | 30.0 |
| `gain` | 增益（dB） | 0.0 |
| `save_every_n` | 每 N 帧存一张，0 = 不存 | 30 |
| `out_dir` | 存图目录 | /tmp/dxi |

## 编译

```bash
cd ~/task_ws
colcon build --packages-select daheng_camera
source install/setup.bash
```

## 运行

```bash
mkdir -p /tmp/dxi
ros2 launch daheng_camera camera.launch.py
```

临时覆盖参数：

```bash
ros2 launch daheng_camera camera.launch.py exposure_time:=5000.0 fps:=10.0
```

## 已知问题

在 WSL 2 中可以编译通过，但运行时会 `GXInitLib` 失败：

```
ERROR;U3VTL;[TLIClient.cpp:186];;[Please call GCInitLib first.]
```

原因是大恒 USB3 相机依赖内核模块 `GxU3VBase.ko`，而 WSL 2 不支持加载自行编译的内核模块（安装 SDK 时 `make -C /lib/modules/.../build M=...` 报
`No rule to make target 'modules'`）。在原生 Ubuntu 上不存在此问题。
