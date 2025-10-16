#!/usr/bin/env python3
"""
Panther机械臂关节位置控制接口
"""

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState


class JointPosControl(Node):
    def __init__(self):
        super().__init__('joint_pos_control')
        
        self.publisher_ = self.create_publisher(JointState, 'joint_commands', 10)
        
        self.get_logger().info("Joint Position Control initialized")

    def publish_joint_command(self, positions):
        """发布关节位置命令"""
        msg = JointState()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.name = [f"joint{i+1}" for i in range(len(positions))]
        msg.position = positions
        
        self.publisher_.publish(msg)
        self.get_logger().info(f"Published joint command: {positions}")


def main(args=None):
    rclpy.init(args=args)
    joint_control = JointPosControl()
    
    try:
        rclpy.spin(joint_control)
    except KeyboardInterrupt:
        pass
    finally:
        joint_control.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()

