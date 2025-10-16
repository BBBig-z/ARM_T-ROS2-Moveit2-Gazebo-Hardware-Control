#!/usr/bin/env python3
"""
Panther机械臂DM电机硬件接口
用于连接DM电机并发布/订阅关节状态
"""

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState
import time


class DMHardwareInterface(Node):
    def __init__(self):
        super().__init__('dm_hardware_interface')
        
        # 订阅关节状态命令
        self.subscription = self.create_subscription(
            JointState,
            'joint_states',
            self.joint_state_callback,
            10)
        
        # 发布实际关节状态
        self.publisher_ = self.create_publisher(JointState, 'real_joint_states', 10)
        self.timer = self.create_timer(0.02, self.publish_real_joint_states)  # 50 Hz

        # 定义关节名称映射到电机ID
        self.joint_to_motor_id = {
            "joint1": 1,
            "joint2": 2,
            "joint3": 3,
            "joint4": 4,
            "joint5": 5,
            "joint6": 6,
            "gripper_1_joint": 7,
        }

        # 初始化电机（这里需要根据实际硬件接口实现）
        self.motor_names = list(self.joint_to_motor_id.keys())
        
        self.get_logger().info("DM Hardware Interface initialized")

    def joint_state_callback(self, msg):
        """接收关节状态命令并发送到电机"""
        motor_ids = []
        motor_values = []

        for name, position in zip(msg.name, msg.position):
            if name in self.motor_names:
                motor_id = self.joint_to_motor_id[name]
                # 这里需要根据实际电机控制协议转换位置值
                motor_value = position  # 简化版本
                motor_ids.append(motor_id)
                motor_values.append(motor_value)

        if motor_ids:
            # 这里应该调用实际的电机控制函数
            self.get_logger().debug(f"Sending to motors: {list(zip(motor_ids, motor_values))}")

    def publish_real_joint_states(self):
        """发布实际的关节状态"""
        joint_state_msg = JointState()
        joint_state_msg.header.stamp = self.get_clock().now().to_msg()
        joint_state_msg.name = self.motor_names
        
        # 这里需要从实际电机读取位置
        # 简化版本：返回零位置
        joint_state_msg.position = [0.0] * len(self.motor_names)
        joint_state_msg.velocity = [0.0] * len(self.motor_names)
        joint_state_msg.effort = [0.0] * len(self.motor_names)

        self.publisher_.publish(joint_state_msg)
        self.get_logger().debug(f"Published joint states")


def main(args=None):
    rclpy.init(args=args)
    hardware_interface = DMHardwareInterface()
    
    try:
        rclpy.spin(hardware_interface)
    except KeyboardInterrupt:
        pass
    finally:
        hardware_interface.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()

