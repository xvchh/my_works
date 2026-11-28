from launch import LaunchDescription
from launch.actions import (
    RegisterEventHandler,
    EmitEvent,
    LogInfo,
    ExecuteProcess,
    TimerAction,
    GroupAction,
    DeclareLaunchArgument,
)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch_ros.actions import Node, PushRosNamespace
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch.conditions import UnlessCondition

def generate_launch_description():
    use_logger_arg = DeclareLaunchArgument(
    'use_logger',
    default_value='true',
    )
    use_logger = LaunchConfiguration('use_logger')

    kill_listener = ExecuteProcess(
        cmd=['bash', '-c', 'pkill -INT -f "lib/demo_nodes_cpp/listener" || true'],
        output='screen',
    )

    talker = Node(
        package='demo_nodes_cpp',
        executable='talker',
        name='talker',
        output='screen',
    )

    listener = Node(
        package='demo_nodes_cpp',
        executable='listener',
        name='listener',
        output='screen',
    )

    monitor = Node(
        package='demo_monitor',
        executable='monitor',
        name='monitor',
        output='screen',
        condition=IfCondition(use_logger),
    )

    demo_group = GroupAction(
        actions=[
            PushRosNamespace('demo'),
            talker,
            listener,
        ]
    )

    on_talker_exit = RegisterEventHandler(
        OnProcessExit(
            target_action=talker,
            on_exit=[
                LogInfo(msg='[launch] talker 已退出，关闭 listener'),
                kill_listener,
            ],
        )
    )

    on_listener_exit = RegisterEventHandler(
        OnProcessExit(
            target_action=listener,
            on_exit=[
                LogInfo(msg='[launch] listener 已退出，准备启动 monitor'),

                EmitEvent(
                    event=Shutdown(reason='monitor disabled'),
                    condition=UnlessCondition(use_logger),
                ),
                
                TimerAction(
                    period=3.0,
                    actions=[
                        LogInfo(msg='[launch] 延时结束，启动 monitor'),
                        monitor,
                    ],
                ),
            ],
        )
    )

    on_monitor_exit = RegisterEventHandler(
        OnProcessExit(
            target_action=monitor,
            on_exit=[
                LogInfo(msg='[launch] monitor 已退出，关闭整个 launch'),
                EmitEvent(event=Shutdown(reason='monitor exited')),
            ],
        )
    )

    return LaunchDescription([
        use_logger_arg,
        demo_group,
        on_talker_exit,
        on_listener_exit,
        on_monitor_exit,
    ])