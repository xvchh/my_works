# daheng_camera

大恒（Daheng Imaging）USB3 工业相机 ROS 2 节点。**相机参数全部来自 yaml 文件**，
支持连续采集、Bayer 转 BGR、按固定间隔存图。

## 文件结构

```
daheng_camera/
├── CMakeLists.txt
├── package.xml
├── README.md
├── include/daheng_camera/
│   └── camera.hpp          # 声明：Config 结构体、gx_ok()、configure()
├── src/
│   └── camera.cpp          # 实现：读 yaml → 下发参数 → DQ/QB 连续取帧 → 存图
├── config/
│   └── camera_params.yaml  # 可调参数
└── launch/
    └── camera.launch.py    # 把 yaml 注入节点
```

## 参数

| 参数 | 含义 | 默认 |
|------|------|------|
| `exposure_time` | 曝光时间（微秒） | 1000.0 |
| `fps` | 采集帧率 | 30.0 |
| `gain` | 增益（dB） | 0.0 |
| `save_every_n` | 每 N 帧存一张图，0 = 不存 | 30 |
| `out_dir` | 存图目录 | `/home/xvch/Desktop/camera_out` |
| `balance_r` | 白平衡 R 通道系数 | 1.0 |
| `balance_g` | 白平衡 G 通道系数 | 1.0 |
| `balance_b` | 白平衡 B 通道系数 | 1.0 |

## 依赖

- ROS 2（humble 测试通过）
- OpenCV
- 大恒 Galaxy Linux SDK（提供 `GxIAPI.h` 与 `libgxiapi.so`）

## 编译

```bash
mkdir -p ~/task_ws/src
# 把本包的 daheng_camera 目录放到 ~/task_ws/src/ 下
cd ~/task_ws
colcon build --packages-select daheng_camera
source install/setup.bash
```

CMake 会自动在 `/opt/Galaxy`、`/usr/include`、`/usr/local/include`、
`$HOME/sdk/galaxy/inc` 等常见位置搜索 SDK。

## 运行

```bash
mkdir -p ~/Desktop/camera_out
ros2 launch daheng_camera camera.launch.py
# 或者临时改参数
ros2 launch daheng_camera camera.launch.py exposure_time:=5000.0 fps:=10.0
```

Ctrl+C 正常退出，会打印本段实测帧率。

## 启动后会发生什么

1. 打开设备并打印**型号与序列号**
2. 打印**已下发的参数**（曝光、帧率、增益、RGB 白平衡）
3. 每秒打印一次**实测帧率**
4. 每 `save_every_n` 帧往 `out_dir` 存一张 PNG

存图目录是 `~/Desktop/camera_out`（即 `/home/xvch/Desktop/camera_out`），
直接打开就能看到图片。

## 已知限制

在 **WSL2** 下可以编译通过，但**运行时会 `GXInitLib` 失败**：

```
ERROR;U3VTL;[TLIClient.cpp:186];;[Please call GCInitLib first.]
```

原因：大恒 USB3 相机依赖内核模块 `GxU3VBase.ko`，WSL2 不支持加载自行编译的
内核模块（安装 SDK 时 `make -C /lib/modules/.../build M=...` 报
`No rule to make target 'modules'`）。**在原生 Ubuntu 上不存在此问题。**
