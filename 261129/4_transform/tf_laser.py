import rclpy
from rclpy.node import Node
from tf2_geometry_msgs import PointStamped
import tf2_ros

import math
from sensor_msgs.msg import LaserScan
from geometry_msgs.msg import TwistStamped


class TFListener(Node):
    def __init__(self):
        super().__init__('tf_laser')

        self.tf_buffer = tf2_ros.Buffer()
        self.tf_listener = tf2_ros.TransformListener(self.tf_buffer, self)

        self.scan_sub = self.create_subscription(LaserScan, '/scan', self.scan_callback, 10)

        self.target_frame = 'hello_base_link'
        self.laser_frame = 'hello_laser'


    def scan_callback(self, msg: LaserScan):
        i = 0
        point = PointStamped()
        angle = msg.angle_min

        point.header.frame_id = self.target_frame
        # point.header.frame_id = 'hello_laser'
        # point.header.frame_id = 'hello_base_link'
        point.header.stamp = rclpy.time.Time().to_msg()

        point.point.x = 0.0
        point.point.y = 0.0
        point.point.z = 0.0

        try:
            transformed = self.tf_buffer.transform(point, self.laser_frame) 
            # transformed = self.tf_buffer.transform(point, 'hello_base_link')
            # transformed = self.tf_buffer.transform(point, 'hello_odom')

        except Exception as e:
            self.get_logger().warn(f"TF not ready: {e}")
            return
    
        self.get_logger().info(f"TF point: x={transformed.point.x:.2f}, y={transformed.point.y:.2f}, z={transformed.point.z:.2f}")


def main():
    rclpy.init()
    node = TFListener()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()

if __name__ == '__main__':
    main()
