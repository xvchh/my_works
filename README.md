# ROS 2 Launch 综合练习

三个功能包演示 launch 的节点启动、参数化、事件链、命名空间与 launch 复用。

## 环境

- Ubuntu 22.04（WSL 2）
- ROS 2 Humble
- 工作空间：`~/launch_task_ws`

## 目录结构

```
launch_task_ws/src/
├── demo_nodes_cpp/src/{talker.cpp, listener.cpp}
├── demo_monitor/src/monitor.cpp
└── demo_bringup/launch/{basic, chain, group, top}.launch.py
```

## 功能包

**demo_nodes_cpp**

- talker：1 Hz 发布 `hello <计数>` 到 `chatter`，满 10 条 `rclcpp::shutdown()` 退出
- listener：订阅 `chatter` 打印，不主动退出

**demo_monitor**

- monitor：启动打印 `[monitor] started, pid=<pid>`；消息追加写入 `monitor_log.txt`；满 15 秒自行退出；被 SIGINT 关闭时打印 `[monitor] shutting down gracefully`

**demo_bringup**

- 只放 launch 文件，不含节点代码

## 编译

```bash
cd ~/launch_task_ws
colcon build
source install/setup.bash
```

修改 launch 文件后必须重新 `colcon build`，否则运行的是 `install/` 里的旧副本。

## launch 文件

### basic.launch.py — 三节点同时启动

```bash
ros2 launch demo_bringup basic.launch.py
ros2 launch demo_bringup basic.launch.py topic:=my_chat talker_name:=xiaowang
```

参数：`topic`（默认 `chatter`）、`talker_name`（默认 `talker`）。

### chain.launch.py — 事件链

```bash
ros2 launch demo_bringup chain.launch.py use_logger:=true
ros2 launch demo_bringup chain.launch.py use_logger:=false
```

参数：`use_logger`（默认 `true`），用 `IfCondition` 控制 monitor 是否启动。

- `true`：talker 满 10 条退出 → 关 listener → 延时 3 秒启 monitor → monitor 15 秒自退出 → Shutdown，约 28 秒
- `false`：talker 满 10 条退出 → 关 listener → 兜底 Shutdown，约 9 秒，日志中不出现任何 monitor 相关行

### top.launch.py — 子 launch 复用

```bash
ros2 launch demo_bringup top.launch.py
```

用 `IncludeLaunchDescription` 引入 `basic.launch.py`，并通过 `launch_arguments` 覆盖 `topic:=my_chat`、`talker_name:=xiaowang`。

## 设计说明

**1. monitor 退出条件**

选「运行满 15 秒自动退出」。因为在 `chain.launch.py` 中 monitor 是等 talker 结束后才启动的，此时无发布者，收不到消息；若用「满 5 条退出」，它永远不会退出。

**2. 关闭 listener 的方案**

方案 B：`ExecuteProcess` + `pkill -INT`。ROS 2 launch 的 `EmitEvent(Shutdown())` 只能关闭整个 launch，没有关闭单个 Node action 的 API，所以用 `pkill -INT -f "lib/demo_nodes_cpp/listener" || true` 发送 SIGINT。

**3. monitor_log.txt 的时机**

写文件在 `basic.launch.py` 中验证（monitor 与 talker 同时启动，可收到 10 条）。`chain.launch.py` 中只验证启动/关闭日志与事件链，日志文件为空属于预期行为。

**4. SIGINT 捕获**

未自行注册 `std::signal`。`rclcpp::init()` 内部已安装处理器，Ctrl+C 后 `spin()` 返回，主函数继续执行并打印关闭日志。

## 已知限制

1. `chain.launch.py` 中 monitor 收不到消息，日志文件为空
2. 关闭单个节点依赖 `pkill`，仅 Linux/WSL 有效
3. `monitor_log.txt` 使用相对路径，生成在运行 `ros2 launch` 的当前目录

## 任务完成进度

均已完成，进阶任务在chain.launch.py中实现
二者异同：均可控制节点，launch 启动节点，lifecycle 管节点状态