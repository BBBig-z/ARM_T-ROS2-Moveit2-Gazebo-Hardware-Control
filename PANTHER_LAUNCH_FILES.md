# Panther MoveIt 配置包 - Launch 文件功能说明

## 📋 所有 Launch 文件总览

`panther_moveit_config` 包包含以下 launch 文件：

### 🎯 **核心功能文件**（已实现）

#### 1. `demo.launch.py` - 主演示启动文件 ⭐
**功能**: 完整的 MoveIt 演示系统
- ✅ 启动 MoveIt MoveGroup
- ✅ 启动 RViz 可视化
- ✅ 支持假控制器和真实控制器
- ✅ 集成规划管道（OMPL、CHOMP、Pilz）
- ✅ 轨迹执行功能

**启动命令**:
```bash
ros2 launch panther_moveit_config demo.launch.py
```

**参数**:
- `pipeline`: 规划管道 (`ompl`, `chomp`, `pilz_industrial_motion_planner`)
- `moveit_controller_manager`: 控制器管理器 (`simple`, `fake`)
- `use_rviz`: 是否启动 RViz (`true`/`false`)

#### 2. `gazebo.launch.py` - Gazebo 仿真 ⭐
**功能**: 启动 Gazebo 物理仿真环境
- ✅ 启动 Gazebo Server 和 Client
- ✅ 加载机器人模型到仿真环境
- ✅ 机器人状态发布器
- ✅ TF 变换发布器

**启动命令**:
```bash
ros2 launch panther_moveit_config gazebo.launch.py
```

**参数**:
- `gazebo_gui`: 是否启动 GUI (`true`/`false`)
- `paused`: 启动时是否暂停 (`true`/`false`)
- `world_name`: 世界文件路径

#### 3. `move_group.launch.py` - MoveGroup 核心节点 ⭐
**功能**: MoveIt 的核心运动规划节点
- ✅ 加载机器人描述（URDF/SRDF）
- ✅ 运动学配置加载
- ✅ 规划场景监控
- ✅ 轨迹执行控制

**启动命令**:
```bash
ros2 launch panther_moveit_config move_group.launch.py
```

#### 4. `moveit_rviz.launch.py` - RViz 可视化 ⭐
**功能**: RViz 配置和启动
- ✅ 加载 MoveIt 专用 RViz 配置
- ✅ 机器人模型显示
- ✅ 交互式标记显示
- ✅ 运动规划面板

**启动命令**:
```bash
ros2 launch panther_moveit_config moveit_rviz.launch.py
```

### 🔧 **子系统文件**（已实现）

#### 5. `planning_context.launch.py` - 规划上下文 ⭐
**功能**: 机器人描述和运动学配置加载
- ✅ URDF 机器人模型加载
- ✅ SRDF 语义描述加载
- ✅ 关节限制配置
- ✅ 运动学求解器配置

#### 6. `planning_pipeline.launch.py` - 规划管道 ⭐
**功能**: 运动规划算法配置
- ✅ OMPL 规划器配置
- ✅ CHOMP 平滑规划器
- ✅ Pilz 工业运动规划器
- ✅ 自定义规划管道支持

#### 7. `trajectory_execution.launch.py` - 轨迹执行 ⭐
**功能**: 轨迹执行和控制器管理
- ✅ 控制器管理器配置
- ✅ 轨迹执行参数设置
- ✅ 关节轨迹控制器
- ✅ 笛卡尔轨迹控制器

#### 8. `sensor_manager.launch.py` - 传感器管理 ⭐
**功能**: 传感器和感知系统配置
- ✅ 3D 传感器配置（Kinect、激光雷达等）
- ✅ 点云处理管道
- ✅ 八叉树地图更新

### 🛠️ **辅助功能文件**（待实现）

#### 9. `default_warehouse_db.launch.py` - 仓库数据库
**功能**: MoveIt Warehouse MongoDB 数据库
- ⏳ 运动规划场景存储
- ⏳ 轨迹库管理
- ⏳ 经验数据收集

#### 10. `joystick_control.launch.py` - 手柄控制
**功能**: 游戏手柄遥控操作
- ⏳ 手柄输入映射
- ⏳ 关节控制命令
- ⏳ 轨迹录制/回放

#### 11. `ros_controllers.launch.py` - ROS 控制器
**功能**: ROS 控制接口
- ⏳ 关节轨迹控制器
- ⏳ 关节状态控制器
- ⏳ 力控控制器

#### 12. `run_benchmark_ompl.launch.py` - OMPL 基准测试
**功能**: 运动规划性能基准测试
- ⏳ 规划时间测试
- ⏳ 成功率统计
- ⏳ 路径质量评估

#### 13. `setup_assistant.launch.py` - 设置助手
**功能**: MoveIt 设置助手 GUI
- ⏳ 可视化配置工具
- ⏳ 参数调优界面
- ⏳ 碰撞检测配置

#### 14. `warehouse.launch.py` - 仓库管理
**功能**: MoveIt Warehouse 数据库管理
- ⏳ 数据库连接配置
- ⏳ 数据备份/恢复
- ⏳ 查询接口

### 📁 **配置文件**

#### 15. `moveit.rviz` - RViz 配置
**功能**: MoveIt 专用 RViz 显示配置
- ✅ 机器人模型显示
- ✅ 交互式标记
- ✅ 运动规划面板
- ✅ 传感器数据显示

#### 16. `empty_world.world` - Gazebo 世界文件
**功能**: 空仿真环境配置
- ✅ 物理引擎配置
- ✅ 地面和天空设置
- ✅ 光照和相机配置

## 🚀 **推荐启动组合**

### 🎮 **完整系统演示**
```bash
# 方式1: 使用优化脚本（推荐）
./run_gpu_nvidia.sh
# 选择选项 4: Gazebo 无头 + MoveIt RViz

# 方式2: 分步启动
ros2 launch panther_moveit_config gazebo.launch.py gazebo_gui:=false &
sleep 5
ros2 launch panther_moveit_config demo.launch.py
```

### 🔧 **单独功能测试**
```bash
# 只启动 MoveIt 规划（无仿真）
ros2 launch panther_moveit_config demo.launch.py

# 只启动 Gazebo 仿真（带 GUI）
ros2 launch panther_moveit_config gazebo.launch.py

# 只启动 RViz 可视化
ros2 launch panther_moveit_config moveit_rviz.launch.py
```

### 📊 **开发调试模式**
```bash
# 启动所有子系统（调试用）
ros2 launch panther_moveit_config move_group.launch.py

# 只启动规划上下文（轻量级）
ros2 launch panther_moveit_config planning_context.launch.py
```

## 📈 **性能和优化建议**

### GPU 加速配置
- ✅ NVIDIA RTX 4060 硬件加速已启用
- ✅ WSLg + D3D12 后端支持
- ✅ OpenGL 4.5 兼容性

### 启动参数优化
- `pipeline=ompl`: 最快的规划管道
- `moveit_controller_manager=simple`: 轻量级控制器
- `gazebo_gui=false`: 无头模式减少资源占用

### 调试技巧
- 使用 `--debug` 参数启用详细日志
- 查看 `~/.ros/log/` 目录的启动日志
- 使用 `ros2 node list` 检查节点状态

## 🔮 **未来扩展**

基于现有的架构，可以轻松添加：

1. **视觉伺服**: 集成相机和视觉处理
2. **力控抓取**: 添加力传感器和控制
3. **自主导航**: 集成 SLAM 和路径规划
4. **多机器人**: 支持多机协作
5. **云端集成**: 远程监控和控制

## 📝 **技术栈总结**

- **核心**: MoveIt2 (运动规划)
- **仿真**: Gazebo Classic
- **可视化**: RViz2
- **控制**: ROS2 Control
- **规划器**: OMPL, CHOMP, Pilz
- **硬件接口**: 抽象控制器接口

这个配置为 Panther 机械臂提供了完整的运动规划和控制解决方案！ 🤖✨

