import rclpy
from rclpy.node import Node
from std_msgs.msg import String


class Talker(Node):
    def __init__(self):
        super().__init__('talker')
        self.publisher_ = self.create_publisher(String, '/key_input', 10)

    def publish_key(self, key):
        msg = String()
        msg.data = key
        self.publisher_.publish(msg)
        self.get_logger().info(f'Publishing key: "{msg.data}"')


def main():
    rclpy.init()
    node = Talker()
    print('w/a/s/d 입력 후 Enter (여러 개 가능: wwd), q 입력 시 종료')

    try:
        while rclpy.ok():
            line = input('> ').strip().lower()
            if line == 'q':
                break
            for key in line:
                if key in ('w', 'a', 's', 'd'):
                    node.publish_key(key)
    except (KeyboardInterrupt, EOFError):
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
