#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <control_msgs/action/follow_joint_trajectory.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <boost/thread/shared_mutex.hpp>
#include <thread>
#include <memory>
#include <vector>
#include <string>

#include "../include/damiao.h"
#include "../include/SerialPort.h"

class DmController {
private:
    // ROS2 节点
    rclcpp::Node::SharedPtr node_;
    
    // ROS2 接口
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr joint_state_pub_;
    rclcpp_action::Server<control_msgs::action::FollowJointTrajectory>::SharedPtr action_server_;
    
    // 硬件接口
    damiao::Motor M1, M2, M3, M4, M5, M6;
    std::shared_ptr<SerialPort> serial1, serial2;
    damiao::Motor_Control dm1, dm2;
    
    // 共享数据
    boost::shared_mutex data_mutex_;
    sensor_msgs::msg::JointState current_joint_state_;

public:
    DmController(rclcpp::Node::SharedPtr node) : node_(node),
        M1(damiao::DM4310,0x01,0x11), M2(damiao::DM4340,0x02,0x12),
        M3(damiao::DM4340,0x03,0x13), M4(damiao::DM4340,0x04,0x14),
        M5(damiao::DM4310,0x05,0x15), M6(damiao::DM4310,0x06,0x16)
    {
        // 初始化硬件
        serial1 = std::make_shared<SerialPort>("/dev/ttyACM0", B921600);
        serial2 = std::make_shared<SerialPort>("/dev/ttyACM1", B921600);
        dm1 = damiao::Motor_Control(serial1);
        dm2 = damiao::Motor_Control(serial2);
        
        // 添加电机到控制器
        dm1.addMotor(&M1);
        dm1.addMotor(&M2);
        dm1.addMotor(&M3);
        dm2.addMotor(&M4);
        dm2.addMotor(&M5);
        dm2.addMotor(&M6);
        
        // 切换到位置-速度模式
        dm1.switchControlMode(M1, damiao::POS_VEL_MODE);
        dm1.switchControlMode(M2, damiao::POS_VEL_MODE);
        dm1.switchControlMode(M3, damiao::POS_VEL_MODE);
        dm2.switchControlMode(M4, damiao::POS_VEL_MODE);
        dm2.switchControlMode(M5, damiao::POS_VEL_MODE);
        dm2.switchControlMode(M6, damiao::POS_VEL_MODE);
        
        // 启用电机
        dm1.enable(M1);
        dm1.enable(M2);
        dm1.enable(M3);
        dm2.enable(M4);
        dm2.enable(M5);
        dm2.enable(M6);
        
        RCLCPP_INFO(node_->get_logger(), "Panther DM Controller initialized successfully!");
        
        // 初始化ROS2
        joint_state_pub_ = node_->create_publisher<sensor_msgs::msg::JointState>("/joint_states", 10);
        
        // 创建动作服务器
        action_server_ = rclcpp_action::create_server<control_msgs::action::FollowJointTrajectory>(
            node_,
            "/panther_controller/follow_joint_trajectory",
            std::bind(&DmController::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
            std::bind(&DmController::handle_cancel, this, std::placeholders::_1),
            std::bind(&DmController::handle_accepted, this, std::placeholders::_1)
        );
        
        // 启动状态发布线程
        std::thread(&DmController::publishJointStates, this).detach();
    }
    
    ~DmController() {
        // 禁用电机
        dm1.disable(M1);
        dm1.disable(M2);
        dm1.disable(M3);
        dm2.disable(M4);
        dm2.disable(M5);
        dm2.disable(M6);
        RCLCPP_INFO(node_->get_logger(), "Panther DM Controller destroyed");
    }
    
    // 关节状态发布线程
    void publishJointStates() {
        rclcpp::Rate rate(100);  // 100Hz
        while (rclcpp::ok()) {
            updateJointStates();
            sensor_msgs::msg::JointState js = current_joint_state_;
            js.header.stamp = node_->now();
            joint_state_pub_->publish(js);
            rate.sleep();
        }
    }
    
    // 更新关节状态
    void updateJointStates() {
        boost::unique_lock<boost::shared_mutex> lock(data_mutex_);
        
        // 刷新电机状态
        dm1.refresh_motor_status(M1);
        dm1.refresh_motor_status(M2);
        dm1.refresh_motor_status(M3);
        dm2.refresh_motor_status(M4);
        dm2.refresh_motor_status(M5);
        dm2.refresh_motor_status(M6);
        
        // 获取当前位置
        double positions[6] = {
            M1.Get_Position(), M2.Get_Position(), M3.Get_Position(),
            M4.Get_Position(), M5.Get_Position(), M6.Get_Position()
        };
        
        double velocities[6] = {
            M1.Get_Velocity(), M2.Get_Velocity(), M3.Get_Velocity(),
            M4.Get_Velocity(), M5.Get_Velocity(), M6.Get_Velocity()
        };
        
        // 更新关节状态
        current_joint_state_.name = {"joint1", "joint2", "joint3", "joint4", "joint5", "joint6"};
        current_joint_state_.position = {positions[0], positions[1], positions[2], positions[3], positions[4], positions[5]};
        current_joint_state_.velocity = {velocities[0], velocities[1], velocities[2], velocities[3], velocities[4], velocities[5]};
    }
    
    // 发送目标位置到电机
    void sendToMotors(const std::vector<double>& positions, const std::vector<double>& velocities) {
        if (positions.size() >= 6 && velocities.size() >= 6) {
            dm1.control_pos_vel(M1, positions[0], velocities[0]);
            dm1.control_pos_vel(M2, positions[1], velocities[1]);
            dm1.control_pos_vel(M3, positions[2], velocities[2]);
            dm2.control_pos_vel(M4, positions[3], velocities[3]);
            dm2.control_pos_vel(M5, positions[4], velocities[4]);
            dm2.control_pos_vel(M6, positions[5], velocities[5]);
            
            RCLCPP_DEBUG(node_->get_logger(), 
                "Sent positions: [%.3f, %.3f, %.3f, %.3f, %.3f, %.3f]",
                positions[0], positions[1], positions[2], positions[3], positions[4], positions[5]);
        }
    }
    
    // ROS2动作服务器回调函数
    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID & uuid,
        std::shared_ptr<const control_msgs::action::FollowJointTrajectory::Goal> goal)
    {
        RCLCPP_INFO(node_->get_logger(), "Received trajectory goal");
        return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    }
    
    rclcpp_action::CancelResponse handle_cancel(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<control_msgs::action::FollowJointTrajectory>> goal_handle)
    {
        RCLCPP_INFO(node_->get_logger(), "Received request to cancel trajectory");
        return rclcpp_action::CancelResponse::ACCEPT;
    }
    
    void handle_accepted(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<control_msgs::action::FollowJointTrajectory>> goal_handle)
    {
        std::thread{std::bind(&DmController::executeTrajectory, this, goal_handle)}.detach();
    }
    
    // 执行轨迹
    void executeTrajectory(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<control_msgs::action::FollowJointTrajectory>> goal_handle)
    {
        const auto goal = goal_handle->get_goal();
        const auto& trajectory = goal->trajectory;
        
        RCLCPP_INFO(node_->get_logger(), "Executing trajectory with %zu points", trajectory.points.size());
        
        rclcpp::Rate rate(100);  // 100Hz控制频率
        
        for (size_t i = 0; i < trajectory.points.size() && rclcpp::ok(); ++i) {
            const auto& point = trajectory.points[i];
            
            if (goal_handle->is_canceling()) {
                auto result = std::make_shared<control_msgs::action::FollowJointTrajectory::Result>();
                goal_handle->canceled(result);
                return;
            }
            
            if (point.positions.size() >= 6 && point.velocities.size() >= 6) {
                sendToMotors(
                    {point.positions[0], point.positions[1], point.positions[2],
                     point.positions[3], point.positions[4], point.positions[5]},
                    {point.velocities[0], point.velocities[1], point.velocities[2],
                     point.velocities[3], point.velocities[4], point.velocities[5]}
                );
            }
            
            // 计算目标时间
            double target_time = point.time_from_start.sec + point.time_from_start.nanosec * 1e-9;
            auto start_time = node_->now();
            
            // 等待直到达到目标时间
            while ((node_->now() - start_time).seconds() < target_time && rclcpp::ok()) {
                rate.sleep();
            }
        }
        
        auto result = std::make_shared<control_msgs::action::FollowJointTrajectory::Result>();
        goal_handle->succeed(result);
        RCLCPP_INFO(node_->get_logger(), "Trajectory execution completed");
    }
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    
    auto node = rclcpp::Node::make_shared("panther_dm_controller");
    DmController controller(node);
    
    RCLCPP_INFO(node->get_logger(), "Panther DM Controller node started");
    rclcpp::spin(node);
    rclcpp::shutdown();
    
    return 0;
}

