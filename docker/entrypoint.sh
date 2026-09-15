#!/usr/bin/env bash
set -eo pipefail
source /opt/ros/humble/setup.bash
source /ws/install/setup.bash

if [[ "${1:-driver}" == "driver" ]]; then
    if [[ $# -gt 0 ]]; then shift; fi
    # SocketCAN belongs to the host network namespace; configure it on the host.
    ip link show dev "${CAN_INTERFACE:-can1}" >/dev/null || {
        echo "SocketCAN interface ${CAN_INTERFACE:-can1} is missing. Configure it on the host and use --network host." >&2
        exit 1
    }
    exec ros2 launch can_decoder nissan_leaf_dynamics_launch.py \
        "can_interface:=${CAN_INTERFACE:-can1}" \
        "vehicle_namespace:=${VEHICLE_NAMESPACE:-car}" \
        "ros_domain_id:=${ROS_DOMAIN_ID:-0}" \
        "ros_localhost_only:=${ROS_LOCALHOST_ONLY:-0}" \
        "rmw_implementation:=${RMW_IMPLEMENTATION:-rmw_cyclonedds_cpp}" "$@"
fi
exec "$@"
