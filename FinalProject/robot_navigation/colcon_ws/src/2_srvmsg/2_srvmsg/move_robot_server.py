import rclpy
from rclpy.node import Node
from custom_interfaces.srv import MoveRobot
import math


class MoveRobotServer(Node):
    def __init__(self):
        super().__init__('srv_server')

        self.srv = self.create_service(MoveRobot, '/move_robot', self.srv_callback)
        self.get_logger().info('Srv Server Ready.')

    def srv_callback(self, request, response):
        response.success = True
        response.result_pose.x = request.current_pose.x + request.distance * math.cos(request.current_pose.theta)
        response.result_pose.y = request.current_pose.y + request.distance * math.sin(request.current_pose.theta)
        response.result_pose.theta = request.current_pose.theta
        
        self.get_logger().info(f'Success: {response.success}')
        self.get_logger().info(f'Result X: [{response.result_pose.x}]')
        self.get_logger().info(f'Result y: [{response.result_pose.y}]')
        self.get_logger().info(f'Result theta: [{response.result_pose.theta}]')
        
        return response


def main():
    rclpy.init()
    node = MoveRobotServer()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
