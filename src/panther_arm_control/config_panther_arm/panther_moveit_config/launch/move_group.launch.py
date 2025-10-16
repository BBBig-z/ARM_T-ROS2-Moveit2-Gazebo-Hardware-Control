from moveit_configs_utils import MoveItConfigsBuilder
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # 声明参数
    use_sim_time_arg = DeclareLaunchArgument(
        "use_sim_time",
        default_value="false",
        description="Use simulation time"
    )
    
    # 获取 use_sim_time 的值
    use_sim_time = LaunchConfiguration("use_sim_time")
    
    # 获取 panther_description 包路径
    panther_description_path = get_package_share_directory('panther_description')
    
    # 根据是否使用仿真时间选择不同的 URDF
    # 如果是 Gazebo 仿真，使用带 world 链接的 URDF
    urdf_file = os.path.join(panther_description_path, "urdf", "panther_with_gazebo.urdf.xacro")
    
    # 构建 MoveIt 配置
    moveit_config = (
        MoveItConfigsBuilder("panther_description", package_name="panther_moveit_config")
        .robot_description(file_path=urdf_file)
        .to_moveit_configs()
    )
    
    # Move Group 节点
    move_group_node = Node(
        package="moveit_ros_move_group",
        executable="move_group",
        output="screen",
        parameters=[
            moveit_config.to_dict(),
            {"use_sim_time": LaunchConfiguration("use_sim_time")},
        ],
    )
    
    return LaunchDescription([
        use_sim_time_arg,
        move_group_node,
    ])

