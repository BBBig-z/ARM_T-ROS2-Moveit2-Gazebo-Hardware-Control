cmake_minimum_required(VERSION 3.8)
project(panther_controller)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 设置C++标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找依赖包
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(control_msgs REQUIRED)
find_package(trajectory_msgs REQUIRED)
find_package(tf2_ros REQUIRED)

# 查找Boost库
find_package(Boost REQUIRED COMPONENTS thread system)

# 包含头文件目录
include_directories(
  include
  ${Boost_INCLUDE_DIRS}
)

# 创建末端执行器目标控制节点
add_executable(ee_goal_control src/ee_goal_control.cpp)
ament_target_dependencies(ee_goal_control 
  rclcpp 
  moveit_ros_planning_interface 
  geometry_msgs 
  tf2_ros
)

# 创建DM电机控制器节点
add_executable(dm_controller src/dm_controller.cpp)
ament_target_dependencies(dm_controller
  rclcpp
  rclcpp_action
  geometry_msgs
  sensor_msgs
  control_msgs
  trajectory_msgs
)
target_link_libraries(dm_controller ${Boost_LIBRARIES})

# 创建零重力模式节点
add_executable(zero_gravity_mode src/zero_gravity_mode.cpp)
ament_target_dependencies(zero_gravity_mode
  rclcpp
  geometry_msgs
  sensor_msgs
)
target_link_libraries(zero_gravity_mode ${Boost_LIBRARIES})

# 创建示教模式节点
add_executable(teach_mode src/teach_mode.cpp)
ament_target_dependencies(teach_mode
  rclcpp
  geometry_msgs
  sensor_msgs
  moveit_ros_planning_interface
)
target_link_libraries(teach_mode ${Boost_LIBRARIES})

# 安装可执行文件
install(TARGETS
  ee_goal_control
  dm_controller
  zero_gravity_mode
  teach_mode
  DESTINATION lib/${PROJECT_NAME}
)

# 安装Python脚本
install(PROGRAMS
  scripts/gui_goal_pose.py
  DESTINATION lib/${PROJECT_NAME}
)

# 安装launch文件
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

# 安装头文件
install(DIRECTORY include/
  DESTINATION include/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

