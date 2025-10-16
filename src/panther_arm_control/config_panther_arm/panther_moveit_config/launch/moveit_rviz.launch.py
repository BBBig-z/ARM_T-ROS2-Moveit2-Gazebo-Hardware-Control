from moveit_configs_utils import MoveItConfigsBuilder
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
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
    
    # 获取 panther_description 包路径
    panther_description_path = get_package_share_directory('panther_description')
    
    # 使用 Gazebo 专用 URDF（包含 world 链接）
    urdf_file = os.path.join(panther_description_path, "urdf", "panther_with_gazebo.urdf.xacro")
    
    # 构建 MoveIt 配置
    moveit_config = (
        MoveItConfigsBuilder("panther_description", package_name="panther_moveit_config")
        .robot_description(file_path=urdf_file)
        .to_moveit_configs()
    )
    
    # RViz 配置文件路径
    rviz_config_file = PathJoinSubstitution([
        get_package_share_directory("panther_moveit_config"),
        "config",
        "moveit.rviz"
    ])
    
    # RViz 节点
    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_config_file],
        parameters=[
            moveit_config.to_dict(),
            {"use_sim_time": LaunchConfiguration("use_sim_time")},
        ],
    )
    
    return LaunchDescription([
        use_sim_time_arg,
        rviz_node,
    ])

