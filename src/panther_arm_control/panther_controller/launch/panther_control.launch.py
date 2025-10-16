from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='panther_controller',
            executable='dm_controller',
            name='dm_controller',
            output='screen',
            parameters=[]
        )
    ])

