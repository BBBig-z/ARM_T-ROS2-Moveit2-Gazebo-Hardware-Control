#!/usr/bin/env python3

import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, TimerAction
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    # 获取包共享目录
    panther_description_share = get_package_share_directory('panther_description')
    panther_moveit_config_share = get_package_share_directory('panther_moveit_config')
    
    # 参数
    gui = LaunchConfiguration('gui', default='false')
    use_rviz = LaunchConfiguration('use_rviz', default='true')
    
    # 声明参数
    declare_gui = DeclareLaunchArgument(
        'gui',
        default_value='false',
        description='是否启动 Gazebo GUI'
    )
    
    declare_use_rviz = DeclareLaunchArgument(
        'use_rviz',
        default_value='true',
        description='是否启动 RViz'
    )
    
    # 启动 Gazebo（Gazebo 必须启动 robot_state_publisher 以供 gazebo_ros2_control 使用）
    gazebo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            PathJoinSubstitution([
                panther_description_share,
                'launch',
                'gazebo.launch.py'
            ])
        ]),
        launch_arguments={
            'gui': gui,
            'use_robot_state_pub': 'false'  # 不启动 joint_state_publisher，但会启动 robot_state_publisher
        }.items()
    )
    
    # 延迟启动 MoveGroup（等待 Gazebo 的控制器完全启动）
    move_group_launch = TimerAction(
        period=8.0,
        actions=[
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource([
                    PathJoinSubstitution([
                        panther_moveit_config_share,
                        'launch',
                        'move_group.launch.py'
                    ])
                ]),
                launch_arguments={
                    'use_sim_time': 'true'  # 使用 Gazebo 仿真时间
                }.items()
            )
        ]
    )
    
    # 延迟启动 RViz（等待 MoveGroup 启动）
    rviz_launch = TimerAction(
        period=10.0,
        actions=[
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource([
                    PathJoinSubstitution([
                        panther_moveit_config_share,
                        'launch',
                        'moveit_rviz.launch.py'
                    ])
                ]),
                launch_arguments={
                    'use_sim_time': 'true'
                }.items(),
                condition=IfCondition(use_rviz)
            )
        ]
    )
    
    return LaunchDescription([
        declare_gui,
        declare_use_rviz,
        gazebo_launch,
        move_group_launch,
        rviz_launch,
    ])

