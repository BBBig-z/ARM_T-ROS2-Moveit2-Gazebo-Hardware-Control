#!/bin/bash

# NVIDIA GPU 加速启动脚本 (RTX 4060 优化)
# 适用于安装了 WSLg 和 NVIDIA 驱动的 WSL2

# 获取脚本所在目录 (自动适配路径)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# 清理函数 - 在退出时杀死所有子进程
cleanup() {
    echo ""
    echo "正在清理进程..."
    
    # 杀死所有子进程
    pkill -P $$ 2>/dev/null
    
    # 杀死 Gazebo 进程
    pkill -9 gzclient 2>/dev/null
    pkill -9 gzserver 2>/dev/null
    pkill -9 ruby 2>/dev/null  # Gazebo 有时用 ruby
    
    # 杀死 RViz
    pkill -9 rviz2 2>/dev/null
    
    # 杀死 spawner
    pkill -9 spawner 2>/dev/null
    
    # 杀死 controller_manager
    pkill -9 controller_manager 2>/dev/null
    
    # 杀死 ros2
    pkill -9 ros2 2>/dev/null
    
    echo "清理完成"
    exit 0
}

# 设置信号捕获
trap cleanup SIGINT SIGTERM EXIT

# Source ROS2 环境
source /opt/ros/humble/setup.bash
source install/setup.bash

# NVIDIA + WSLg GPU 加速配置
export LD_LIBRARY_PATH=/usr/lib/wsl/lib:$LD_LIBRARY_PATH

# NVIDIA 专用设置
export __NV_PRIME_RENDER_OFFLOAD=1
export __GLX_VENDOR_LIBRARY_NAME=nvidia
export LIBGL_ALWAYS_INDIRECT=0

# WSLg D3D12 后端优化
export MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA
export MESA_GL_VERSION_OVERRIDE=4.5
export MESA_GLSL_VERSION_OVERRIDE=450

# Gazebo OGRE 渲染器优化
export OGRE_RTShader_Write=0
export GAZEBO_MASTER_URI=http://localhost:11345

# RViz2 优化
export ROS_DOMAIN_ID=0

# 禁用不必要的警告
export QT_LOGGING_RULES="*.debug=false;qt.qpa.*=false"

# 清理之前的 Gazebo 进程（使用 || true 避免失败时中断）
pkill -9 gzclient || true
pkill -9 gzserver || true
sleep 2

# 测试 OpenGL (如果安装了 mesa-utils)
if command -v glxinfo &> /dev/null; then
    echo "OpenGL 信息:"
    glxinfo | grep -E "OpenGL version|OpenGL renderer"
    echo ""
fi

echo "================================"
echo "启动选项"
echo "================================"
echo "1. URDF 模型可视化 (RViz + Joint State Publisher GUI)"
echo "2. MoveIt Mock 系统 (推荐，无需 Gazebo) ⭐⭐⭐ 推荐"
echo "3. Gazebo + MoveIt (可视化规划，待修复)"
echo "4. DM 控制器测试 (Panther Controller)"
echo ""

read -p "请选择 [1/2/3/4]: " choice

case $choice in
    1)
        echo ""
        echo "启动 URDF 模型可视化 (GPU 加速)..."
        echo "可以通过 GUI 手动调节关节角度"
        ros2 launch panther_description display.launch.py use_gui:=true
        ;;
    2)
        echo ""
        echo "启动 MoveIt Mock 系统 ..."
        echo "使用 ros2_control Mock 系统，无需 Gazebo"
        echo "包含: MoveIt + RViz + 模拟控制器"
        echo "额外启动 TF 查看器 RViz..."
        
        # 启动主系统
        ros2 launch panther_moveit_config panther_moveit_mock.launch.py use_rviz:=true &
        MAIN_PID=$!
        
        # 等待系统启动
        sleep 5
        
        # 启动额外的 RViz 用于查看 TF 树
        echo "启动 TF 关系查看器..."
        LC_ALL=zh_CN.UTF-8 LANG=zh_CN.UTF-8 ros2 run rviz2 rviz2 -d $(ros2 pkg prefix panther_description)/share/panther_description/config/tf_viewer.rviz &
        
        # 等待主进程
        wait $MAIN_PID
        ;;
    3)
        echo ""
        echo "启动 Gazebo + MoveIt (GPU 加速，可视化)..."
        echo "Gazebo GUI 和 MoveIt 同时运行"
        echo "额外启动 TF 查看器 RViz..."
        
        # 启动主系统
        ros2 launch panther_moveit_config gazebo_moveit.launch.py gui:=true use_rviz:=true &
        MAIN_PID=$!
        
        # 等待系统启动
        sleep 8
        
        # # 启动额外的 RViz 用于查看 TF 树
        # echo "启动 TF 关系查看器..."
        LC_ALL=zh_CN.UTF-8 LANG=zh_CN.UTF-8 ros2 run rviz2 rviz2 -d $(ros2 pkg prefix panther_description)/share/panther_description/config/tf_viewer.rviz &
        
        # 等待主进程
        wait $MAIN_PID
        ;;
    4)
        echo ""
        echo "启动 DM 控制器..."
        echo "这将启动 Panther 的 DM 控制器节点"
        echo "额外启动 TF 查看器 RViz..."
        
        # 启动 DM 控制器
        ros2 launch panther_controller panther_control.launch.py &
        sleep 3
        
        # 启动第一个 RViz（状态监控）
        echo "正在启动状态监控 RViz..."
        ros2 run rviz2 rviz2 -d $(ros2 pkg prefix panther_description)/share/panther_description/urdf.rviz &
        sleep 2
        
        # 启动第二个 RViz（TF 查看器）
        echo "启动 TF 关系查看器..."
        LC_ALL=zh_CN.UTF-8 LANG=zh_CN.UTF-8 ros2 run rviz2 rviz2 -d $(ros2 pkg prefix panther_description)/share/panther_description/config/tf_viewer.rviz &
        
        # 保持运行
        wait
        ;;
    *)
        echo "无效选择"
        exit 1
        ;;

esac
