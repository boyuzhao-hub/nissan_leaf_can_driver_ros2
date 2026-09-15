#!/usr/bin/env python3
import argparse
import rclpy
from rclpy.node import Node
from can_msgs.msg import Frame

try:
    import can
except Exception as exc:
    raise RuntimeError(
        'python-can is required: sudo apt install python3-can'
    ) from exc


class CanBridge(Node):
    def __init__(self, interface: str = 'can1'):
        super().__init__('can0_bridge')
        self.declare_parameter('interface', interface)
        configured_interface = (
            self.get_parameter('interface').get_parameter_value().string_value
        )
        self.interface = configured_interface or interface
        self.pub = self.create_publisher(Frame, 'can_rx', 100)
        self.get_logger().info(f'Listening on {self.interface}')
        self.bus = can.interface.Bus(
            channel=self.interface,
            bustype='socketcan'
        )

    def spin_once(self):
        msg = self.bus.recv(timeout=1.0)
        if msg is None:
            return
        # can_msgs/Frame represents classic CAN only (including RTR frames).
        if msg.is_fd or not 0 <= msg.dlc <= 8 or len(msg.data) > 8:
            return
        frame = Frame()
        # SocketCAN supplies the kernel receive time in the system clock domain.
        # Using now() here would include time spent waiting in the receive queue.
        seconds = int(msg.timestamp)
        carry, nanoseconds = divmod(
            round((msg.timestamp - seconds) * 1_000_000_000), 1_000_000_000)
        frame.header.stamp.sec = seconds + carry
        frame.header.stamp.nanosec = nanoseconds
        frame.id = msg.arbitration_id
        frame.is_extended = bool(msg.is_extended_id)
        frame.is_rtr = bool(msg.is_remote_frame)
        frame.is_error = bool(msg.is_error_frame)
        frame.dlc = msg.dlc
        data = bytearray(8)
        data[:len(msg.data)] = msg.data
        frame.data = list(data)
        self.pub.publish(frame)


def main(argv=None):
    rclpy.init(args=argv)
    parser = argparse.ArgumentParser()
    parser.add_argument(
        '--interface',
        default='can1',
        help='SocketCAN interface (default: can1)'
    )
    args, _ = parser.parse_known_args(argv)

    node = None
    try:
        node = CanBridge(interface=args.interface)
        while rclpy.ok():
            node.spin_once()
            rclpy.spin_once(node, timeout_sec=0.0)
    except KeyboardInterrupt:
        pass
    finally:
        if node is not None:
            node.bus.shutdown()
            node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
