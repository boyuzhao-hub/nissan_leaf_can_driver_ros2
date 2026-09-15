# Jetson AGX Orin Docker deployment

## Prerequisites

Use a Jetson AGX Orin with a working Jetson Linux installation and Docker Engine
with Compose v2. This image uses Ubuntu 22.04 / ROS 2 Humble userspace and builds
for `linux/arm64`. It performs CPU-only SocketCAN/ROS work and does not require
CUDA, GPU device mounts or the NVIDIA container runtime. The host supplies the
CAN drivers, pin configuration and network interface.

For the built-in CAN controller, configure the appropriate carrier-board pinmux
and use an external CAN transceiver with compatible 3.3 V logic. On the NVIDIA
AGX Orin developer kit, J30 uses pins 29/31 for CAN0 RX/TX and 37/33 for CAN1
RX/TX. Custom carrier boards may differ. Connect the vehicle CAN-H/CAN-L to the
transceiver bus side; they must not connect directly to the Jetson logic pins.
Follow the [NVIDIA CAN guide for your installed Jetson Linux release](https://docs.nvidia.com/jetson/archives/r36.5/DeveloperGuide/HR/ControllerAreaNetworkCan.html)
for pinmux, transceiver and driver setup. A USB SocketCAN adapter uses its own
driver instead of `mttcan`.

The Docker build and ARM64 execution have not been run in the development
environment, which has no Docker engine. Build on the Jetson as below, then run
the virtual-CAN test before connecting to the car.

## 1. Build on the Jetson

Copy or clone this repository onto the Jetson, then run from its root:

```bash
uname -m  # should report aarch64
docker build --platform linux/arm64 -t nissan-leaf-can:humble .
docker image inspect nissan-leaf-can:humble --format '{{.Architecture}}'
```

The official [ROS image](https://hub.docker.com/_/ros) tag
`humble-ros-base-jammy` supports ARM64. The build uses that tag for both compilation
and runtime, and includes the custom ROS messages, CycloneDDS, python-can,
`can-utils` and `iproute2`. It needs internet access for image/package downloads.
Upstream base tags and apt packages can change; record the resulting image ID
when collecting test data. `ROS_IMAGE` can be overridden with an approved digest
through `--build-arg ROS_IMAGE=...` when freezing a deployment.

Optional full verification inside the build:

```bash
docker build --platform linux/arm64 --target test -t nissan-leaf-can:test .
```

On an x86 computer with a Docker Buildx builder already configured for ARM64
emulation or a remote ARM64 builder, build and export a transferable image:

```bash
docker buildx build --platform linux/arm64 --load -t nissan-leaf-can:humble .
docker save -o nissan-leaf-can-arm64.tar nissan-leaf-can:humble
```

Copy the tar file to the Jetson and run `docker load -i nissan-leaf-can-arm64.tar`.
See [Docker multi-platform builds](https://docs.docker.com/build/building/multi-platform/)
for builder/emulation setup. A normal x86 image will not run natively on Orin.

## 2. Verify the complete receive path with virtual CAN

These commands send synthetic data **only to `vcan0`**, a virtual interface that
is separate from the physical vehicle bus. This requires host kernel `vcan`
support. Install the host utilities and create the interface once:

```bash
sudo apt-get update
sudo apt-get install -y can-utils iproute2
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set vcan0 up
CAN_INTERFACE=vcan0 docker compose up -d
docker compose exec can-driver /entrypoint.sh bash
# Inside the container:
./start_vehicle_can.sh vcan0
```

In a second terminal, start the subscriber before sending the test frame:

```bash
docker compose exec can-driver /entrypoint.sh ros2 topic echo /car/speed
```

Then send from the Jetson host:

```bash
cansend vcan0 284#2710271013880000
```

Expect `wheel_speed_fr: 50.0`, `wheel_speed_fl: 50.0`, and
`vehicle_speed_from_abs: 50.0`. The front-wheel source stamp must be nonzero;
fields supplied by other CAN IDs remain zero until their frames arrive.
If the first frame arrives before DDS discovery completes, send it again.
Stop the virtual test before switching interfaces:

```bash
docker compose down
sudo ip link delete vcan0
```

## 3. Configure physical CAN on the host

After transceiver/pinmux setup, load built-in controller drivers if needed:

```bash
sudo modprobe can
sudo modprobe can_raw
sudo modprobe mttcan
ip -br link
```

For a USB adapter, use the interface supplied by its driver. The example below
uses `can1` at 500 kbit/s, matching the existing workspace defaults. Confirm the
interface and bus bitrate for your connection; the DBC does not define bitrate.
Configure it while the driver container is stopped:

```bash
sudo ip link set can1 down
sudo ip link set can1 type can bitrate 500000 listen-only on loopback off fd off restart-ms 0
sudo ip link set can1 up
ip -details -statistics link show can1
timeout 5 candump can1
```

Verify `LISTEN-ONLY`, bitrate 500000 and incoming frames. If listen-only setup
fails, resolve controller/driver support before connecting for passive testing.
Do not run the NVIDIA transmit/loopback examples on the connected vehicle bus.
Check the correct CAR-CAN connection, vehicle wake state and termination if
traffic is absent; do not add termination blindly to an already terminated bus.

## 4. Start receiving vehicle data

The image starts a shell by default. Rebuild the image after updating this
repository so it includes `/ws/start_vehicle_can.sh`. Open the container from
the Jetson host:

```bash
CAN_INTERFACE=can1 docker compose up -d
docker compose exec can-driver /entrypoint.sh bash
```

Inside the container (the working directory is `/ws`), start the driver manually:

```bash
./start_vehicle_can.sh
# Or select another interface explicitly:
# ./start_vehicle_can.sh can0
```

The image sets `CONFIGURE_CAN=0`, so the script uses the CAN interface already
configured on the host. The script defaults to the `CAN_INTERFACE` environment
value, with a positional argument taking precedence. ROS output appears in this
terminal. Press Ctrl+C to stop the driver and return to the shell; type `exit`
to leave the shell. The Compose container stays running until
`docker compose down`. Launch the script only once per interface.

For `can0`, substitute `CAN_INTERFACE=can0`. The compose file uses host
networking so the container can see host SocketCAN interfaces and participate
in ROS DDS discovery. It drops Linux capabilities and does not configure CAN.
No privileged mode or `/dev` mount is needed for an already configured SocketCAN
network interface. [Docker host networking](https://docs.docker.com/engine/network/drivers/host/)
shares the host network namespace.

Equivalent command without Compose:

```bash
docker run --rm -it --init --name nissan-leaf-can --network host \
  --cap-drop ALL --security-opt no-new-privileges \
  -e CAN_INTERFACE=can1 \
  nissan-leaf-can:humble
# Inside the container:
./start_vehicle_can.sh
```

With `docker run --rm -it`, exiting the main shell stops and removes the
container. For another shell while it runs, use
`docker exec -it nissan-leaf-can /entrypoint.sh bash`.

Inspect topics from another terminal. `docker compose exec` does not run the
image entrypoint automatically, so invoke it explicitly to source ROS:

```bash
docker compose exec can-driver /entrypoint.sh ros2 topic list -t
docker compose exec can-driver /entrypoint.sh ros2 topic hz /car/can_rx
docker compose exec can-driver /entrypoint.sh ros2 topic echo /car/speed
docker compose exec can-driver /entrypoint.sh ros2 topic echo /car/powertrain
docker compose exec can-driver /entrypoint.sh ros2 topic echo /car/steering
```

Record raw CAN frames on the host for comparison with the DBC:

```bash
timeout 60 candump -L can1 > leaf-car-can.log
```

Stop with `docker compose down`. CAN remains configured on the host. There is
no automatic container restart policy, so early tests stay under operator
control. Check both node processes in the launch terminal if either raw or
decoded traffic stops. The image entrypoint also accepts arbitrary commands, for example
`docker run --rm nissan-leaf-can:humble ros2 pkg list`.

For automatic launch, explicitly append `driver` to the image command:

```bash
docker run --rm --init --network host --cap-drop ALL \
  --security-opt no-new-privileges -e CAN_INTERFACE=can1 \
  nissan-leaf-can:humble driver
```

## Ethernet subscribers and timestamps

The default ROS domain is 0, namespace is `/car`, and middleware is CycloneDDS.
Compose accepts `ROS_DOMAIN_ID`, `ROS_LOCALHOST_ONLY`, and `VEHICLE_NAMESPACE`
environment overrides. Set the same domain on subscribers and build/source
`nissan_leaf_msgs` there, as described in the main README.

`start_vehicle_can.sh` fixes the ROS domain to 0, namespace to `/car`, and
middleware to CycloneDDS, matching its native-host behavior. To use the container
environment overrides for those ROS settings, manually run `/entrypoint.sh driver`
instead of `./start_vehicle_can.sh`.

If selecting a specific Ethernet interface with CycloneDDS XML, mount the file
read-only and set its container path. For example, add this to a Compose override
file and pass both files using `docker compose -f compose.yaml -f override.yaml`:

```yaml
services:
  can-driver:
    volumes:
      - /absolute/host/path/cyclonedds.xml:/etc/cyclonedds.xml:ro
    environment:
      CYCLONEDDS_URI: file:///etc/cyclonedds.xml
```

PTP/Chrony stays on the host. The container shares the host system clock, and
the bridge uses SocketCAN receive timestamps. Check each `*_stamp` for stale or
missing contributing frames. See [the DBC audit](DBC_AUDIT.md) for steering
ambiguity, units and model-year limitations before interpreting car data.
