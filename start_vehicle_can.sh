#!/usr/bin/env bash

set -eo pipefail

PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

if [[ $# -gt 1 ]]; then
    echo "Usage: $0 [CAN_INTERFACE]" >&2
    exit 2
fi

CAN_INTERFACE="${1:-${CAN_INTERFACE:-can1}}"
CAN_BITRATE="${CAN_BITRATE:-500000}"
ROS_DOMAIN_ID=0
ROS_LOCALHOST_ONLY=0
RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
VEHICLE_NAMESPACE=car
CONFIGURE_CAN="${CONFIGURE_CAN:-1}"
DRY_RUN="${DRY_RUN:-0}"
ROS_SETUP="${ROS_SETUP:-/opt/ros/humble/setup.bash}"
WORKSPACE_SETUP="${WORKSPACE_SETUP:-${PROJECT_ROOT}/install/setup.bash}"

if [[ ! "${CAN_INTERFACE}" =~ ^[[:alnum:]_.:-]+$ ]]; then
    echo "Invalid CAN interface name: ${CAN_INTERFACE}" >&2
    exit 2
fi

if [[ ! "${CAN_BITRATE}" =~ ^[1-9][0-9]*$ ]]; then
    echo "CAN_BITRATE must be a positive integer." >&2
    exit 2
fi

if [[ ! "${ROS_DOMAIN_ID}" =~ ^[0-9]+$ ]] ||
   (( 10#${ROS_DOMAIN_ID} > 232 )); then
    echo "ROS_DOMAIN_ID must be an integer from 0 to 232." >&2
    exit 2
fi

if [[ "${ROS_LOCALHOST_ONLY}" != "0" && "${ROS_LOCALHOST_ONLY}" != "1" ]]; then
    echo "ROS_LOCALHOST_ONLY must be 0 or 1." >&2
    exit 2
fi

if [[ "${CONFIGURE_CAN}" != "0" && "${CONFIGURE_CAN}" != "1" ]]; then
    echo "CONFIGURE_CAN must be 0 or 1." >&2
    exit 2
fi

if [[ "${DRY_RUN}" != "0" && "${DRY_RUN}" != "1" ]]; then
    echo "DRY_RUN must be 0 or 1." >&2
    exit 2
fi

if [[ ! -r "${ROS_SETUP}" ]]; then
    echo "ROS 2 setup file not found: ${ROS_SETUP}" >&2
    exit 1
fi

if [[ ! -r "${WORKSPACE_SETUP}" ]]; then
    echo "Workspace has not been built: ${WORKSPACE_SETUP}" >&2
    echo "Run 'source ${ROS_SETUP} && colcon build' once first." >&2
    exit 1
fi

# ROS-generated setup files do not guarantee compatibility with nounset.
set +u
source "${ROS_SETUP}"
source "${WORKSPACE_SETUP}"
set -u

export ROS_DOMAIN_ID ROS_LOCALHOST_ONLY RMW_IMPLEMENTATION

if ! command -v ros2 >/dev/null 2>&1; then
    echo "The ros2 command is unavailable after sourcing ${ROS_SETUP}." >&2
    exit 1
fi

if ! ros2 pkg prefix rmw_cyclonedds_cpp >/dev/null 2>&1; then
    echo "CycloneDDS RMW is not installed: rmw_cyclonedds_cpp" >&2
    echo "Run 'sudo apt install ros-humble-rmw-cyclonedds-cpp' first." >&2
    exit 1
fi

for package_name in can_bridge can_decoder nissan_leaf_msgs; do
    if ! ros2 pkg prefix "${package_name}" >/dev/null 2>&1; then
        echo "ROS package is not installed in this workspace: ${package_name}" >&2
        echo "Run 'source ${ROS_SETUP} && colcon build' once first." >&2
        exit 1
    fi
done

echo "CAN interface : ${CAN_INTERFACE}"
echo "CAN bitrate   : ${CAN_BITRATE} bit/s"
echo "ROS domain ID : ${ROS_DOMAIN_ID}"
echo "ROS middleware: ${RMW_IMPLEMENTATION}"
echo "ROS namespace : /${VEHICLE_NAMESPACE}"
if [[ -n "${CYCLONEDDS_URI:-}" ]]; then
    echo "Cyclone config: inherited from CYCLONEDDS_URI"
else
    echo "Cyclone config: automatic network-interface selection"
fi

if [[ "${DRY_RUN}" == "1" ]]; then
    if [[ "${CONFIGURE_CAN}" == "1" ]]; then
        printf 'Would run: sudo ip link set %q down\n' "${CAN_INTERFACE}"
        printf 'Would run: sudo ip link set %q type can bitrate %q listen-only on restart-ms 0\n' \
            "${CAN_INTERFACE}" "${CAN_BITRATE}"
        printf 'Would run: sudo ip link set %q up\n' "${CAN_INTERFACE}"
    fi
    printf 'Would run: ros2 launch can_decoder nissan_leaf_dynamics_launch.py can_interface:=%q vehicle_namespace:=%q ros_domain_id:=%q ros_localhost_only:=%q rmw_implementation:=%q\n' \
        "${CAN_INTERFACE}" "${VEHICLE_NAMESPACE}" "${ROS_DOMAIN_ID}" \
        "${ROS_LOCALHOST_ONLY}" "${RMW_IMPLEMENTATION}"
    exit 0
fi

if [[ "${CONFIGURE_CAN}" == "1" ]]; then
    for command_name in ip sudo; do
        if ! command -v "${command_name}" >/dev/null 2>&1; then
            echo "Required command not found: ${command_name}" >&2
            exit 1
        fi
    done

    if ! ip link show dev "${CAN_INTERFACE}" >/dev/null 2>&1; then
        echo "CAN interface does not exist: ${CAN_INTERFACE}" >&2
        echo "Check the adapter/driver, or pass the correct interface name." >&2
        exit 1
    fi

    echo "Configuring ${CAN_INTERFACE} in listen-only mode..."
    sudo ip link set "${CAN_INTERFACE}" down
    sudo ip link set "${CAN_INTERFACE}" type can \
        bitrate "${CAN_BITRATE}" listen-only on restart-ms 0
    sudo ip link set "${CAN_INTERFACE}" up
    ip -details link show dev "${CAN_INTERFACE}"
else
    echo "Skipping CAN setup because CONFIGURE_CAN=0."
fi

exec ros2 launch can_decoder nissan_leaf_dynamics_launch.py \
    "can_interface:=${CAN_INTERFACE}" \
    "vehicle_namespace:=${VEHICLE_NAMESPACE}" \
    "ros_domain_id:=${ROS_DOMAIN_ID}" \
    "ros_localhost_only:=${ROS_LOCALHOST_ONLY}" \
    "rmw_implementation:=${RMW_IMPLEMENTATION}"
