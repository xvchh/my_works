# tf2 坐标变换作业

## 环境

- Ubuntu 22.04（WSL2）
- ROS 2 Humble

## 目录结构

```
tf_ws/
└── src/
    └── tf_demo/
        ├── CMakeLists.txt
        ├── package.xml
        └── src/
            ├── static_tf_broadcaster.cpp
            ├── tf_listener.cpp
            └── turtle_tf_broadcaster.cpp
```

## 功能包

`tf_demo` 包含三个可执行文件：

- `static_tf_broadcaster` — 第 1 题，发布 `base_link → laser` 的静态变换
- `tf_listener` — 第 1 题，每 1 秒查询并打印该变换
- `turtle_tf_broadcaster` — 第 2 题，订阅小乌龟位姿，发布 `world → turtle1` 的动态变换

## 依赖

```
rclcpp
tf2
tf2_ros
geometry_msgs
turtlesim
```

## 编译

```bash
cd ~/tf_ws
colcon build
source install/setup.bash
```

修改代码或 launch 文件后必须重新 `colcon build`。

## 1. 静态 TF

雷达安装位置：相对车体中心前方 0.35 m、高 0.18 m、向下倾斜 10°。

```bash
ros2 run tf_demo static_tf_broadcaster
```

等价命令行：

```bash
ros2 run tf2_ros static_transform_publisher 0.35 0 0.18 0 0.1745 0 base_link laser
```

监听节点：

```bash
ros2 run tf_demo tf_listener
```

预期输出：

```
translation: 0.35 0.00 0.18
rotation:    roll=0.00 pitch=10.00 yaw=0.00 (deg)
```

`lookupTransform` 的两个参数顺序是 `(target, source)`：

- 第一个参数是基准坐标系，这里是 `base_link`
- 第二个参数是被描述的对象，这里是 `laser`
- 返回值描述的是第二个参数相对于第一个参数的位姿

## 2. 动态 TF

需要四个终端。

终端 1：

```bash
ros2 run turtlesim turtlesim_node
```

终端 2：

```bash
ros2 run turtlesim turtle_teleop_key
```

终端 3：

```bash
ros2 run tf_demo turtle_tf_broadcaster
```

终端 4（验证）：

```bash
ros2 run tf2_ros tf2_echo world turtle1
```

在终端 2 中按方向键控制乌龟移动，终端 4 的 `Translation` 与 `Rotation` 会实时变化。

## 验证

命令行验证：

```bash
ros2 run tf2_ros tf2_echo base_link laser
```

生成 TF 树图：

```bash
ros2 run tf2_tools view_frames
```

当前目录会生成 `frames.pdf`，其中可见 `base_link → laser` 与 `world → turtle1` 两条边。

RViz 验证：

```bash
rviz2
```

- Fixed Frame 设为 `world`（第 1 题用 `base_link`）
- `Add` → `TF`
- `Marker Scale` 调到 2~3

## 实现说明

### 倾斜角取正值

`setRPY(0, 0.1745, 0)` 中的 pitch 取正 0.1745（10°）。绕 Y 轴正向旋转会使 X 轴向下偏转，因此正值对应雷达向下倾斜。

### 静态与动态广播器的区别

- 静态用 `StaticTransformBroadcaster`，发布到 `/tf_static`，发一次即可，适用于固定安装的传感器
- 动态用 `TransformBroadcaster`，发布到 `/tf`，每收到一次位姿就发一次，适用于运动中的物体

### 时间戳

动态 TF 必须填写 `header.stamp`，否则 tf2 缓存无法按时间排序，查询会失败。静态 TF 的时间戳不参与插值。

### 查询时间点

查询静态变换时使用 `tf2::TimePointZero`，表示取最新可用数据，可避免因时间戳导致的外推错误。

### 父子关系

- 静态：`frame_id = "base_link"`，`child_frame_id = "laser"`
- 动态：`frame_id = "world"`，`child_frame_id = "turtle1"`

写反会导致 RViz 中坐标轴位置和运动方向异常。

## 已知限制

- `tf_listener` 只在终端打印，不发布任何话题
- `turtle_tf_broadcaster` 的帧名固定为 `turtle1`，不支持多只乌龟
- WSL2 环境下 RViz 需要软件渲染，启动前需设置 `export LIBGL_ALWAYS_SOFTWARE=1`
