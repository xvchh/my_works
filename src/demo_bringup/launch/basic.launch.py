from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    topic_arg = DeclareLaunchArgument(
        'topic',
        default_value='chatter',
        description='话题名称'
    )
    talker_name_arg = DeclareLaunchArgument(
        'talker_name',
        default_value='talker',
        description='talker 节点名称'
    )

    topic = LaunchConfiguration('topic')
    talker_name = LaunchConfiguration('talker_name')

    return LaunchDescription([
        topic_arg,
        talker_name_arg,

        Node(
            package='demo_nodes_cpp',
            executable='talker',
            name=talker_name,
            output='screen',
            remappings=[('chatter', topic)],
        ),
        Node(
            package='demo_nodes_cpp',
            executable='listener',
            name='listener',
            output='screen',
            remappings=[('chatter', topic)],
        ),
        Node(
            package='demo_monitor',
            executable='monitor',
            name='monitor',
            output='screen',
            remappings=[('chatter', topic)],
        ),
    ])