"""Verify classic-CAN conversion and preservation of kernel receive times."""
import unittest
from unittest.mock import Mock

import can

from can_bridge.can0_bridge import CanBridge


class BridgeTest(unittest.TestCase):
    def convert(self, message):
        # Run the production method with only its I/O boundary mocked.
        bridge = Mock()
        bridge.bus.recv.return_value = message
        CanBridge.spin_once(bridge)
        return bridge.pub.publish

    def test_timestamp_and_padding(self):
        publish = self.convert(can.Message(
            timestamp=1720000000.125, arbitration_id=2, is_extended_id=False,
            data=[0x12, 0x34, 0x56, 0, 0]))
        frame = publish.call_args.args[0]
        self.assertEqual(frame.id, 2)
        self.assertEqual(frame.dlc, 5)
        self.assertEqual(list(frame.data), [0x12, 0x34, 0x56, 0, 0, 0, 0, 0])
        self.assertEqual(frame.header.stamp.sec, 1720000000)
        self.assertEqual(frame.header.stamp.nanosec, 125000000)
        self.assertFalse(frame.is_extended)

    def test_fd_and_oversized_frames_are_ignored(self):
        for msg in (can.Message(is_fd=True, data=bytes(8)),
                    can.Message(data=bytes(12)),
                    can.Message(dlc=9, data=bytes(8)),
                    None):
            with self.subTest(msg=msg):
                self.convert(msg).assert_not_called()

    def test_remote_and_error_flags(self):
        for flag, ros_flag in [('is_remote_frame', 'is_rtr'),
                               ('is_error_frame', 'is_error')]:
            msg = can.Message(arbitration_id=0x123, dlc=8, **{flag: True})
            frame = self.convert(msg).call_args.args[0]
            self.assertTrue(getattr(frame, ros_flag))
            self.assertTrue(frame.is_extended)
            self.assertEqual(frame.dlc, 8)
            self.assertEqual(len(frame.data), 8)


if __name__ == '__main__':
    unittest.main()
