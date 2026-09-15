"""Exercise the real ROS executable using synthetic ROS frames (no CAN TX)."""
import os
import random
import signal
import subprocess
import tempfile
import time
import unittest

import rclpy
from ament_index_python.packages import get_package_prefix
from can_msgs.msg import Frame
from nissan_leaf_msgs.msg import Brake, Powertrain, Speed, SteeringAngle

from dbc_reference import MAPPING, message


class RosDecoderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        rclpy.init()
        cls.addClassCleanup(rclpy.shutdown)
        cls.node = rclpy.create_node('dbc_verification')
        cls.addClassCleanup(cls.node.destroy_node)
        cls.namespace = f'/dbc_test_{os.getpid()}'
        cls.received = {name: [] for name in ('steering', 'powertrain', 'brake', 'speed')}
        cls.subscriptions = [cls.node.create_subscription(
            kind, cls.namespace + '/' + name,
            lambda msg, topic=name: cls.received[topic].append(msg), 100)
            for name, kind in [('steering', SteeringAngle), ('powertrain', Powertrain),
                               ('brake', Brake), ('speed', Speed)]]
        cls.publisher = cls.node.create_publisher(Frame, cls.namespace + '/can_rx', 100)
        executable = (get_package_prefix('can_decoder') +
                      '/lib/can_decoder/vehicle_dynamics_node')
        cls.log = tempfile.TemporaryFile(mode='w+')
        cls.addClassCleanup(cls.log.close)
        cls.process = subprocess.Popen([
            executable, '--ros-args', '-r', '__ns:=' + cls.namespace
        ], stdout=cls.log, stderr=subprocess.STDOUT)

        def stop():
            cls.process.send_signal(signal.SIGINT)
            try:
                cls.process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                cls.process.kill()
                cls.process.wait(timeout=5)
        cls.addClassCleanup(stop)
        deadline = time.monotonic() + 15
        while time.monotonic() < deadline:
            rclpy.spin_once(cls.node, timeout_sec=0.05)
            if (cls.publisher.get_subscription_count() and
                    all(cls.node.count_publishers(cls.namespace + '/' + topic)
                        for topic in cls.received)):
                return
            if cls.process.poll() is not None:
                break
        cls.log.seek(0)
        raise AssertionError('Decoder discovery failed:\n' + cls.log.read())

    def wait_until(self, predicate, timeout=3):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            rclpy.spin_once(self.node, timeout_sec=0.02)
            if predicate():
                return
        self.fail('Timed out waiting for decoded ROS message')

    def test_all_mappings_cache_timestamps_and_rejection(self):
        expected_values = {topic: {} for topic in self.received}
        expected_stamps = {topic: {} for topic in self.received}
        rng = random.Random(2026)
        seq = 0
        for payload_kind in ('zero', 'ones', 'random'):
            for can_id, groups in MAPPING.items():
                dbc_msg = message(can_id)
                payload = (rng.randbytes(dbc_msg.length) if payload_kind == 'random'
                           else bytes([255 if payload_kind == 'ones' else 0]) * dbc_msg.length)
                frame = Frame()
                frame.id = can_id
                frame.dlc = len(payload)
                frame.data = list(payload.ljust(8, b'\0'))
                seq += 1
                frame.header.stamp.sec = 1720000000 + seq
                frame.header.stamp.nanosec = 123456789
                decoded = dbc_msg.decode(payload, decode_choices=False)
                before = {topic: len(items) for topic, items in self.received.items()}
                self.publisher.publish(frame)
                self.wait_until(lambda: all(len(self.received[topic]) > before[topic]
                                            for topic, _, _ in groups))
                for topic, stamp_field, fields in groups:
                    actual = self.received[topic][-1]
                    expected_values[topic].update({field: decoded[dbc_field]
                                                   for field, dbc_field in fields.items()})
                    if stamp_field:
                        expected_stamps[topic][stamp_field] = frame.header.stamp
                    with self.subTest(can_id=hex(can_id), payload=payload_kind, topic=topic):
                        self.assertEqual(actual.header.stamp, frame.header.stamp)
                        self.assertEqual(actual.header.frame_id, topic)
                        # Check cached fields from other contributing frames as well.
                        for field, value in expected_values[topic].items():
                            self.assertAlmostEqual(getattr(actual, field), value, places=9)
                        for field in actual.get_fields_and_field_types():
                            if field.endswith('_stamp'):
                                expected = expected_stamps[topic].get(field)
                                if expected is None:
                                    self.assertEqual(getattr(actual, field).sec, 0)
                                    self.assertEqual(getattr(actual, field).nanosec, 0)
                                else:
                                    self.assertEqual(getattr(actual, field), expected)

        # Flush delivery before checking that invalid frames publish nothing.
        for _ in range(10):
            rclpy.spin_once(self.node, timeout_sec=0.02)
        before = {topic: len(items) for topic, items in self.received.items()}
        for can_id in MAPPING:
            length = message(can_id).length
            for flag in ('is_error', 'is_rtr', 'is_extended'):
                frame = Frame(id=can_id, dlc=length)
                setattr(frame, flag, True)
                self.publisher.publish(frame)
            for dlc in (0, length - 1, length + 1, 255):
                self.publisher.publish(Frame(id=can_id, dlc=dlc))
                rclpy.spin_once(self.node, timeout_sec=0.01)
        self.publisher.publish(Frame(id=0x7FF, dlc=8))
        for _ in range(20):
            rclpy.spin_once(self.node, timeout_sec=0.02)
        self.assertEqual(before, {topic: len(items) for topic, items in self.received.items()})
        # A zero source stamp falls back to the decoder's system clock.
        self.publisher.publish(Frame(id=2, dlc=5))
        self.wait_until(lambda: len(self.received['steering']) > before['steering'])
        self.assertGreater(self.received['steering'][-1].header.stamp.sec, 0)


if __name__ == '__main__':
    unittest.main()
