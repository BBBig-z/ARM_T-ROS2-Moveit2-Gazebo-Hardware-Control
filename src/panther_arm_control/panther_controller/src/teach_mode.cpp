#include "rclcpp/rclcpp.hpp"
#include "../include/6Dof_dyna.h"
#include "../include/damiao.h"
#include "../include/SerialPort.h"
#include "unistd.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <thread>
#include <boost/thread/shared_mutex.hpp>
#include "sensor_msgs/msg/joint_state.hpp"
#include <vector>
#include <fstream>
#include <atomic>
#include <array>

// 硬件控制参数
constexpr double RECORD_RATE = 500.0;    // 记录频率
constexpr double RECORD_DURATION = 20.0; // 记录时长
constexpr double RETURN_SPEED = 0.5;     // 返回速度比例

// 单个关节状态数据结构
struct JointState {
    double position;    // 关节位置（弧度）
    double velocity;    // 关节速度（弧度/秒）
};

// 单帧数据（所有关节+时间戳）
struct JointFrame {
    double timestamp;   // 时间戳（相对于记录开始时间）
    std::array<JointState, 6> joints; // 6个关节状态
};

// 全局数据存储
std::vector<JointFrame> motion_buffer; // 动作数据缓冲区
std::array<double, 6> initial_positions; // 初始关节位置（弧度）
std::shared_ptr<rclcpp::Node> g_node; // 全局节点指针

// 硬件控制对象
damiao::Motor M1(damiao::DM4310,0x01, 0x11);
damiao::Motor M2(damiao::DM4340,0x02, 0x12);
damiao::Motor M3(damiao::DM4340,0x03, 0x13);
damiao::Motor M4(damiao::DM4340,0x04, 0x14);
damiao::Motor M5(damiao::DM4310,0x05, 0x15);
damiao::Motor M6(damiao::DM4310,0x06, 0x16);

damiao::Motor motors[] = {M1, M2, M3, M4, M5, M6};

std::shared_ptr<SerialPort> serial1;
std::shared_ptr<SerialPort> serial2;
damiao::Motor_Control dm1(serial1);
damiao::Motor_Control dm2(serial2);

void add_all_motors(){
    dm1.addMotor(&M1);
    dm1.addMotor(&M2);
    dm1.addMotor(&M3);
    dm2.addMotor(&M4);
    dm2.addMotor(&M5);
    dm2.addMotor(&M6);
}

void change_motor_mode_MIT(){
    dm1.switchControlMode(M1,damiao::MIT_MODE);
    dm1.switchControlMode(M2,damiao::MIT_MODE);
    dm1.switchControlMode(M3,damiao::MIT_MODE);
    dm2.switchControlMode(M4,damiao::MIT_MODE);
    dm2.switchControlMode(M5,damiao::MIT_MODE);
    dm2.switchControlMode(M6,damiao::MIT_MODE);
}

void change_motor_mode_PosVel(){
    dm1.switchControlMode(M1,damiao::POS_VEL_MODE);
    dm1.switchControlMode(M2,damiao::POS_VEL_MODE);
    dm1.switchControlMode(M3,damiao::POS_VEL_MODE);
    dm2.switchControlMode(M4,damiao::POS_VEL_MODE);
    dm2.switchControlMode(M5,damiao::POS_VEL_MODE);
    dm2.switchControlMode(M6,damiao::POS_VEL_MODE);
}

void enable_all_motors() {
    dm1.enable(M1);
    dm1.enable(M2);
    dm1.enable(M3);
    dm2.enable(M4);
    dm2.enable(M5);
    dm2.enable(M6);
    RCLCPP_INFO(g_node->get_logger(), "All motors enabled");
}

void disable_all_motors() {
    dm1.disable(M1);
    dm1.disable(M2);
    dm1.disable(M3);
    dm2.disable(M4);
    dm2.disable(M5);
    dm2.disable(M6);
}

void refresh_motor_states() {
    dm1.refresh_motor_status(M1);
    dm1.refresh_motor_status(M2);
    dm1.refresh_motor_status(M3);
    dm2.refresh_motor_status(M4);
    dm2.refresh_motor_status(M5);
    dm2.refresh_motor_status(M6);
}

// 根据关节索引获取位置
double get_joint_position(int index) {
    switch(index) {
        case 0: return M1.Get_Position();
        case 1: return M2.Get_Position();
        case 2: return M3.Get_Position();
        case 3: return M4.Get_Position();
        case 4: return M5.Get_Position();
        case 5: return M6.Get_Position();
        default: throw std::out_of_range("Invalid joint index");
    }
}

// 根据关节索引获取速度
double get_joint_velocity(int index) {
    switch(index) {
        case 0: return M1.Get_Velocity();
        case 1: return M2.Get_Velocity();
        case 2: return M3.Get_Velocity();
        case 3: return M4.Get_Velocity();
        case 4: return M5.Get_Velocity();
        case 5: return M6.Get_Velocity();
        default: throw std::out_of_range("Invalid joint index");
    }
}

void record_phase() {
    RCLCPP_INFO(g_node->get_logger(), "Start recording for %.1f seconds...", RECORD_DURATION);
    
    // 切换到MIT模式（力矩控制模式，便于被动拖动）
    change_motor_mode_MIT();

    rclcpp::Rate rate(RECORD_RATE);
    auto start_time = g_node->now();
    auto last_print_time = start_time;
    
    while((g_node->now() - start_time).seconds() < RECORD_DURATION && rclcpp::ok()) {
        double q[6] = {0,0,0,0,0,0};
        double vel[6] = {0,0,0,0,0,0};
        double f[6] = {0,0,0,0,0,0};
        
        // 刷新电机状态
        refresh_motor_states();
        
        // 构建当前帧数据
        JointFrame frame;
        frame.timestamp = (g_node->now() - start_time).seconds();
        
        // 填充关节数据
        for(int i=0; i<6; ++i) {
            frame.joints[i] = {
                .position = get_joint_position(i),
                .velocity = get_joint_velocity(i)
            };
            q[i] = get_joint_position(i);
            vel[i] = get_joint_velocity(i);
        }
        
        // 摩擦力补偿
        if(vel[0]<-0.006)  f[0] = 0.06*vel[0];
        if(vel[0]>0.006)   f[0] = 0.06*vel[0];
        if(vel[1]<-0.006)  f[1] = -0.1+0.05*vel[1];
        if(vel[1]>0.006)   f[1] = 0.1+0.05*vel[1];
        if(vel[2]<-0.006)  f[2] = -0.2+0.1*vel[2];
        if(vel[2]>0.006)   f[2] = 0.2+0.1*vel[2];
        if(vel[3]<-0.006)  f[3] = -0.30+0.2*vel[3];
        if(vel[3]>0.006)   f[3] = 0.30+0.2*vel[3];
        if(vel[4]<-0.01)   f[4] = 0.03-0.05*vel[4];
        if(vel[4]>0.01)    f[4] = -0.03-0.05*vel[4];

        // 计算重力补偿
        VectorXd tau = compute_gravity_compensation(q);
        tau[0] = tau[0] + f[0];
        tau[1] = tau[1] + f[1];
        tau[2] = tau[2] + f[2];
        tau[3] = tau[3] + f[3];
        tau[4] = tau[4] + f[4];
        tau[5] = tau[5] + f[5];
        
        // 发送力矩控制命令
        dm1.control_mit(M1, 0.0, 0.0, 0.0, 0.0, tau[0]);
        dm1.control_mit(M2, 0.0, 0.0, 0.0, 0.0, tau[1]);
        dm1.control_mit(M3, 0.0, 0.0, 0.0, 0.0, tau[2]);
        dm2.control_mit(M4, 0.0, 0.0, 0.0, 0.0, tau[3]);
        dm2.control_mit(M5, 0.0, 0.0, 0.0, 0.0, tau[4]);
        dm2.control_mit(M6, 0.0, 0.0, 0.0, 0.0, tau[5]);

        // 每秒打印进度
        if ((g_node->now() - last_print_time).seconds() >= 1.0) {
            RCLCPP_INFO(g_node->get_logger(), "Recording progress: %.1f/%.1f seconds",
                    frame.timestamp, RECORD_DURATION);
            last_print_time = g_node->now();
        }

        // 存入缓冲区
        motion_buffer.push_back(frame);
        
        rate.sleep();
    }
    
    RCLCPP_INFO(g_node->get_logger(), "Recording completed. Saved %lu frames", motion_buffer.size());
}

void save_recording(const std::string& filename) {
    std::ofstream file(filename);
    file << "timestamp,j1_pos,j1_vel,j2_pos,j2_vel,j3_pos,j3_vel,j4_pos,j4_vel,j5_pos,j5_vel,j6_pos,j6_vel\n";
    for (const auto& frame : motion_buffer) {
        file << frame.timestamp;
        for (const auto& joint : frame.joints) {
            file << "," << joint.position << "," << joint.velocity;
        }
        file << "\n";
    }
    RCLCPP_INFO(g_node->get_logger(), "Data saved to %s", filename.c_str());
}

void return_to_initial(bool slow_return) {
    RCLCPP_INFO(g_node->get_logger(), "Returning to initial positions...");
    
    change_motor_mode_PosVel();

    rclcpp::Rate rate(200);
    constexpr int STEPS = 800;

    for(int step=0; step<STEPS; ++step) {
        for(int i=0; i<6; ++i) {
            double ratio = slow_return ? 
                static_cast<double>(step+1)/STEPS :
                1.0;

            double target = initial_positions[i] * ratio + 
                           motors[i].Get_Position() * (1.0 - ratio);

            if(i < 3) {
                dm1.control_pos_vel(motors[i], target, 0.3);
            } 
            else {
                dm2.control_pos_vel(motors[i], target, 0.3);
            }
        }
        rate.sleep();
    }

    sleep(2);
}

void replay_phase() {
    RCLCPP_INFO(g_node->get_logger(), "Starting motion replay...");
    
    change_motor_mode_MIT();

    rclcpp::Rate rate(RECORD_RATE);
    size_t frame_counter = 0;
    
    while(frame_counter < motion_buffer.size() && rclcpp::ok()) {
        auto& frame = motion_buffer[frame_counter];
        double current_pos[6];

        refresh_motor_states();
        for(int i=0; i<6; ++i) {
            current_pos[i] = get_joint_position(i);
        }

        VectorXd tau = compute_gravity_compensation(current_pos);

        // 设置每个关节的位置和速度
        for(int i=0; i<6; ++i) {
            const auto& state = frame.joints[i];
            
            if(i==0){
                dm1.control_mit(motors[i], 25.0, 1.5, state.position, state.velocity, tau[0]);
            }
            else if(i==1){
                dm1.control_mit(motors[i], 52.0, 1.0, state.position, state.velocity, tau[1]);
            }
            else if(i==2){
                dm1.control_mit(motors[i], 65.0, 1.5, state.position, state.velocity, tau[2]);
            }
            else if(i==3){
                dm2.control_mit(motors[i], 40.0, 1.0, state.position, state.velocity, tau[3]);
            }
            else if(i==4){
                dm2.control_mit(motors[i], 10.0, 1.0, state.position, state.velocity, tau[4]);
            }
            else if(i==5){
                dm2.control_mit(motors[i], 10.0, 1.0, state.position, state.velocity, tau[5]);
            }
        }
        ++frame_counter;
        rate.sleep();
    }
    
    RCLCPP_INFO(g_node->get_logger(), "Replay completed");
}

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    g_node = rclcpp::Node::make_shared("panther_teach_mode");

    serial1 = std::make_shared<SerialPort>("/dev/ttyACM0", B921600);
    serial2 = std::make_shared<SerialPort>("/dev/ttyACM1", B921600);
    dm1 = damiao::Motor_Control(serial1);
    dm2 = damiao::Motor_Control(serial2);
    
    add_all_motors();
    enable_all_motors();
    
    initial_positions = {0,0,0,0,0,0};

    // 主执行流程
    return_to_initial(true);
    record_phase();
    return_to_initial(true);
    replay_phase();
    return_to_initial(true);
    save_recording("panther_motion_data.csv");

    RCLCPP_INFO(g_node->get_logger(), "Teach mode completed");
    rclcpp::shutdown();
    disable_all_motors();
    return 0;
}

