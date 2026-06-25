#!/usr/bin/env python3
"""
A ROS2 bridge that reads SocketCAN interface (can0) using python-can
and publishes `can_msgs/msg/Frame` on topic `can_rx`.

Dependencies:
  pip3 install python-can
  (Also source ROS2 to have rclpy and can_msgs available)

Run:
  source /opt/ros/humble/setup.bash
  python3 src/can_decoder/scripts/can0_bridge.py --interface can0

"""
import argparse
import rclpy
from rclpy.node import Node
from can_msgs.msg import Frame

try:
    import can
except Exception as e:
    raise RuntimeError('python-can is required: pip3 install python-can') from e

class Can0Bridge(Node):
    def __init__(self, interface: str = 'can0'):
        super().__init__('can0_bridge')
        self.pub = self.create_publisher(Frame, 'can_rx', 100)
        self.interface = interface

        # Use python-can SocketCAN interface
        self.bus = can.interface.Bus(channel=self.interface, bustype='socketcan')
        self.get_logger().info(f'Listening on {self.interface}')

    def spin_once(self):
        msg = self.bus.recv(timeout=1.0)
        if msg is None:
            return
        frame = Frame()
        frame.header.stamp = self.get_clock().now().to_msg()
        frame.id = msg.arbitration_id
        frame.is_extended = msg.is_extended_id
        frame.is_rtr = msg.is_remote_frame
        frame.is_error = False
        # dlc and data
        frame.dlc = msg.dlc
        data = bytearray(8)
        data[:len(msg.data)] = msg.data
        frame.data = list(data)
        self.pub.publish(frame)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--interface', default='can0', help='SocketCAN interface (default: can0)')
    args = parser.parse_args()

    rclpy.init()
    node = Can0Bridge(interface=args.interface)

    try:
        while rclpy.ok():
            node.spin_once()
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()
