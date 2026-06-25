# Nissan ROS2 CAN Decoder

This workspace contains ROS2 packages for decoding Nissan CAN bus data and publishing vehicle dynamics realted messages.

## Packages

- `can_bridge`: a Python `ament_python` package that reads SocketCAN (`can0`) and publishes `can_msgs/msg/Frame` on `/can_rx`.
- `can_decoder`: a ROS2 C++ package that decodes CAN frames from `/can_rx` and publishes:
  - `/steering` — `nissan_leaf_msgs/SteeringAngle`
  - `/powertrain` — `nissan_leaf_msgs/Powertrain`
  - `/brake` — `nissan_leaf_msgs/Brake`
  - `/speed` — `nissan_leaf_msgs/Speed`
- `nissan_leaf_msgs`: custom ROS2 messages for vehicle dynamics.

## Usage

```bash
source /opt/ros/humble/setup.bash
colcon build
source install/setup.bash
ros2 launch can_decoder run_all_launch.py
```

### Custom CAN interface

```bash
ros2 launch can_decoder run_all_launch.py can_interface:=can1
```

## Dependencies

- ROS2 Humble
- `python-can` for SocketCAN bridge

Install `python-can`:

```bash
pip3 install --user python-can
```
