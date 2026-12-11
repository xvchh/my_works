import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    pkg_share = get_package_share_directory('daheng_camera')
    params_file = os.path.join(pkg_share, 'config', 'camera_params.yaml')

    return LaunchDescription([
        Node(
            package='daheng_camera',
            executable='camera_node',
            name='dxi_camera',
            output='screen',
            parameters=[params_file],
        )
    ])
