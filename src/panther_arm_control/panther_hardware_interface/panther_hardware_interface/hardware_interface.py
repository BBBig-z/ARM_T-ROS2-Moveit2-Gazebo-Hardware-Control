#!/usr/bin/env python3
"""
Panther机械臂通用硬件接口
模拟版本，用于测试
"""

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState


class HardwareInterface(Node):
    def __init__(self):
        super().__init__('hardware_interface')
        
        self.subscription = self.create_subscription(
            JointState,
            'joint_states',
            self.joint_state_callback,
            10)
        
        self.publisher_ = self.create_publisher(JointState, 'real_joint_states', 10)
        self.timer = self.create_timer(0.02, self.publish_real_joint_states)

        # 定义关节名称
        self.joint_names = [
            "joint1",
            "joint2",
            "joint3",
            "joint4",
            "joint5",
            "joint6",
            "gripper_1_joint",
        ]

        self.current_positions = [0.0] * len(self.joint_names)
        
        self.get_logger().info("Hardware Interface initialized (simulation mode)")

    def joint_state_callback(self, msg):
        """接收关节状态命令"""
        for i, name in enumerate(msg.name):
            if name in self.joint_names:
                idx = self.joint_names.index(name)
                if i < len(msg.position):
                    self.current_positions[idx] = msg.position[i]

    def publish_real_joint_states(self):
        """发布实际的关节状态"""
        joint_state_msg = JointState()
        joint_state_msg.header.stamp = self.get_clock().now().to_msg()
        joint_state_msg.name = self.joint_names
        joint_state_msg.position = self.current_positions
        joint_state_msg.velocity = [0.0] * len(self.joint_names)
        joint_state_msg.effort = [0.0] * len(self.joint_names)

        self.publisher_.publish(joint_state_msg)


def main(args=None):
    rclpy.init(args=args)
    hardware_interface = HardwareInterface()
    
    try:
        rclpy.spin(hardware_interface)
    except KeyboardInterrupt:
        pass
    finally:
        hardware_interface.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()

