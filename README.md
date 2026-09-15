# Nissan ROS 2 CAN Decoder

This ROS 2 Humble workspace reads a Nissan Leaf AZE0 SocketCAN interface and
publishes decoded vehicle data. The bridge is receive-only: it does not send CAN
frames.

## DBC verification and Jetson Docker deployment

The generated decoder matches `CAR-can_AZE0.dbc` (cantools 41.2.1). The ROS node
publishes 30 signals from 13 CAN IDs; it does not publish every DBC signal as a
decoded topic. See the [verification report](docs/DBC_AUDIT.md) for the signal
table, automated tests and DBC ambiguities, especially steering sign/byte order.

For the Jetson AGX Orin, follow the [Docker deployment guide](docs/JETSON_DOCKER.md).
It includes an ARM64 build, a virtual-CAN smoke test, passive vehicle CAN setup
and topic inspection. The Docker configuration is provided; an image has not
been built in this development environment because Docker is unavailable.

After configuring CAN on the Jetson host:

```bash
docker build --platform linux/arm64 -t nissan-leaf-can:humble .
CAN_INTERFACE=can1 docker compose up -d
docker compose exec can-driver /entrypoint.sh bash
# Inside the container:
./start_vehicle_can.sh
```

The container opens a shell by default. Launch the script manually from `/ws`;
it uses the host-configured CAN interface (`CONFIGURE_CAN=0` in the image).
Use `./start_vehicle_can.sh can0` to select another interface. See the Docker
guide for topic inspection from a second terminal.

## Published topics

| Topic | Type | Contents |
| --- | --- | --- |
| `/car/can_rx` | `can_msgs/msg/Frame` | Raw received CAN frames |
| `/car/steering` | `nissan_leaf_msgs/msg/SteeringAngle` | Steering angle and rate |
| `/car/powertrain` | `nissan_leaf_msgs/msg/Powertrain` | Motor current, throttle and regenerative braking data |
| `/car/brake` | `nissan_leaf_msgs/msg/Brake` | Brake pressure and brake status |
| `/car/speed` | `nissan_leaf_msgs/msg/Speed` | Vehicle/wheel speeds and the raw x354 ABS pulse signal |

The grouped topics cache the latest values received from their contributing CAN
IDs. Immediately after startup, a field remains zero until its source CAN frame
has been received at least once. Each group of fields has its own `*_stamp`; use
that stamp, rather than only the aggregate header, to detect stale source frames.

## Both computers

The vehicle and subscriber computers use Ubuntu 22.04, ROS 2 Humble, and
CycloneDDS. Install the common middleware and time-synchronization tools on both:

```bash
sudo apt update
sudo apt install ros-humble-rmw-cyclonedds-cpp linuxptp chrony
```

Configure the Ethernet/PTP link and the LinuxPTP/Chrony services according to
the system design before starting this driver. If the system supplies a
`CYCLONEDDS_URI`, use the same participant/network configuration for all ROS
nodes on that computer.

## Vehicle computer (CAN publisher)

Install the CAN-specific runtime dependencies:

```bash
sudo apt install ros-humble-can-msgs python3-can can-utils
```

Build the workspace once after installing the dependencies:

```bash
cd /path/to/nissan_leaf_can_driver_ros2
source /opt/ros/humble/setup.bash
colcon build
```

After each system boot, start the publisher with one command:

```bash
cd /path/to/nissan_leaf_can_driver_ros2
./start_vehicle_can.sh
```

The script defaults to `can1`, 500 kbit/s, listen-only mode,
`ROS_DOMAIN_ID=0`, `ROS_LOCALHOST_ONLY=0`, and CycloneDDS through
`rmw_cyclonedds_cpp`. Both ROS nodes run in the `/car` namespace, producing the
topics listed above. The script asks for `sudo` only while configuring the CAN
interface. These ROS settings are applied by the script, so no `export` commands
are needed and old values in the calling shell are ignored. An existing
`CYCLONEDDS_URI` is preserved so the driver uses the same Ethernet participant
configuration as the other ROS nodes. To use a different CAN interface, pass it
as the optional argument:

```bash
./start_vehicle_can.sh can0
```

If SocketCAN is already configured by systemd or NetworkManager, prevent the
script from taking the interface down and up again:

```bash
CONFIGURE_CAN=0 ./start_vehicle_can.sh
```

The launch file has the same defaults, so a manually configured interface can
also be started without launch arguments:

```bash
source /opt/ros/humble/setup.bash
source install/setup.bash
ros2 launch can_decoder nissan_leaf_dynamics_launch.py
```

Before the first ROS run, it is useful to verify that `can1` is receiving
traffic:

```bash
ip -details -statistics link show can1
timeout 5 candump can1
```

`candump` must show traffic before starting ROS. If the adapter rejects
`listen-only on`, consult its driver documentation before using active mode on a
vehicle. If no frames appear, check that the vehicle is awake, CAN-H/CAN-L and
ground are correct, both bus ends are terminated, and the bitrate matches the
connected Nissan CAN bus.

In another terminal on the same computer:

```bash
source /opt/ros/humble/setup.bash
source /path/to/nissan_leaf_can_driver_ros2/install/setup.bash

ros2 topic list -t
ros2 topic hz /car/can_rx
ros2 topic echo /car/speed
```

## Ethernet subscriber computer

Give both Ethernet ports static addresses in the same subnet. For example:

- Vehicle computer: `192.168.100.2/24`
- Subscriber computer: `192.168.100.1/24`

First identify the Ethernet interface on each computer with `ip -br link`. For a
temporary configuration (until reboot), run the following on the vehicle
computer; this machine currently uses `eno1`:

```bash
sudo ip address replace 192.168.100.2/24 dev eno1
sudo ip link set eno1 up
```

On the subscriber computer, replace `enp3s0` with its actual Ethernet interface:

```bash
ETHERNET_INTERFACE=enp3s0
sudo ip address replace 192.168.100.1/24 dev "$ETHERNET_INTERFACE"
sudo ip link set "$ETHERNET_INTERFACE" up
```

Verify the link from the subscriber computer:

```bash
ping 192.168.100.2
```

The vehicle computer must likewise be able to reach the CycloneDDS participant
at `192.168.100.1`.

Install the same ROS 2 distribution on the subscriber computer. Clone this
workspace there and build at least the custom message package so the ROS CLI and
compiled subscribers know the topic types:

```bash
cd /path/to/nissan_leaf_can_driver_ros2
source /opt/ros/humble/setup.bash
colcon build --packages-select nissan_leaf_msgs
source install/setup.bash

ros2 topic list -t
ros2 topic echo /car/speed
```

ROS 2 defaults to domain 0 on the subscriber when `ROS_DOMAIN_ID` is unset. If
that computer has old ROS settings in its shell startup files, explicitly set
`ROS_DOMAIN_ID=0`, `ROS_LOCALHOST_ONLY=0`, and
`RMW_IMPLEMENTATION=rmw_cyclonedds_cpp` there. Both computers must use compatible
message definitions and the same CycloneDDS participant/network configuration.
The Ethernet/PTP setup and LinuxPTP/Chrony services are system prerequisites;
this driver uses the synchronized system clock for CAN receive timestamps but
does not reconfigure those services. DDS discovery uses multicast UDP by
default, so the Ethernet connection must allow multicast and the host firewalls
must allow ROS 2/DDS UDP traffic. Diagnose discovery independently with `ros2
multicast receive` on one computer and `ros2 multicast send` on the other.

## Safety note

The application does not send CAN data or control frames. A normal active CAN
controller can still send acknowledgements and error flags; with incorrect bus
timing, automatic bus-off restart can repeatedly disturb the vehicle network.
Use a controller and driver that support listen-only mode for passive monitoring.
