import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource


def generate_launch_description():
    pkg_share = get_package_share_directory('demo_bringup')

    basic_launch = os.path.join(pkg_share, 'launch', 'basic.launch.py')

    include_basic = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(basic_launch),
        launch_arguments={
            'topic': 'my_chat',
            'talker_name': 'xiaowang',
        }.items(),
    )

    return LaunchDescription([
        include_basic,
    ])