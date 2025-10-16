#!/usr/bin/env python3

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, TimerAction
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
from moveit_configs_utils import MoveItConfigsBuilder
import os


def generate_launch_description():
    """MoveIt 启动文件 - 使用 Mock 系统（不需要 Gazebo）"""
    
    package_path = get_package_share_directory("panther_moveit_config")

    # 获取 panther_description 包路径
    panther_description_path = get_package_share_directory('panther_description')
    
    # 构建 MoveIt 配置（使用 Mock 专用 URDF）
    moveit_config = (
        MoveItConfigsBuilder("panther_description", package_name="panther_moveit_config")
        .robot_description(
            file_path=os.path.join(panther_description_path, "urdf", "panther_with_mock.urdf.xacro")
        )
        .robot_description_semantic(file_path=os.path.join(package_path, "config", "panther_description.srdf"))
        .joint_limits(file_path=os.path.join(package_path, "config", "joint_limits.yaml"))
        .planning_pipelines(pipelines=["ompl", "chomp", "pilz_industrial_motion_planner"])
        .to_moveit_configs()
    )

    # 参数
    use_rviz = LaunchConfiguration("use_rviz", default="true")
    use_sim_time = LaunchConfiguration("use_sim_time", default="false")

    # 声明参数
    declare_use_rviz = DeclareLaunchArgument(
        "use_rviz", 
        default_value="true",
        description="是否启动 RViz"
    )

    declare_use_sim_time = DeclareLaunchArgument(
        "use_sim_time",
        default_value="false",
        description="是否使用仿真时间"
    )

    # Robot State Publisher
    robot_state_publisher = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        name="robot_state_publisher",
        output="screen",
        parameters=[moveit_config.robot_description]
    )

    # ros2_control 节点（使用 Mock 系统）
    ros2_control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        output="screen",
        parameters=[
            moveit_config.robot_description,
            os.path.join(package_path, "config", "ros2_controllers_mock.yaml")
        ]
    )

    # 延迟启动控制器（增加延迟以确保 controller_manager 完全准备好）
    load_joint_state_broadcaster = TimerAction(
        period=3.0,  # 增加到 3 秒
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["joint_state_broadcaster"],
                output="screen"
            )
        ]
    )

    load_arm_controller = TimerAction(
        period=4.0,  # 增加到 4 秒
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["panther_arm_controller"],
                output="screen"
            )
        ]
    )

    load_gripper_controller = TimerAction(
        period=5.0,  # 增加到 5 秒
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["gripper_controller"],
                output="screen"
            )
        ]
    )

    # MoveGroup 节点
    move_group_node = Node(
        package="moveit_ros_move_group",
        executable="move_group",
        output="screen",
        parameters=[
            moveit_config.to_dict(),
            {"use_sim_time": use_sim_time},
        ],
    )

    # RViz 节点
    rviz_config_file = os.path.join(package_path, "config", "moveit.rviz")
    rviz_node = Node(
        package="rviz2",
        condition=IfCondition(use_rviz),
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_config_file],
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.planning_pipelines,
            moveit_config.robot_description_kinematics,
            moveit_config.joint_limits,
        ],
    )

    return LaunchDescription([
        declare_use_rviz,
        declare_use_sim_time,
        robot_state_publisher,
        ros2_control_node,
        load_joint_state_broadcaster,
        load_arm_controller,
        load_gripper_controller,
        move_group_node,
        rviz_node,
    ])

