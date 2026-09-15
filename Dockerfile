# syntax=docker/dockerfile:1
ARG ROS_IMAGE=ros:humble-ros-base-jammy
FROM ${ROS_IMAGE} AS runtime-base
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
RUN apt-get update && apt-get install -y --no-install-recommends \
      ros-humble-can-msgs \
      ros-humble-rmw-cyclonedds-cpp \
      python3-can can-utils iproute2 \
    && rm -rf /var/lib/apt/lists/*

FROM runtime-base AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential python3-colcon-common-extensions \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /ws
COPY src/ src/
RUN source /opt/ros/humble/setup.bash && \
    colcon build --merge-install \
      --cmake-args -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF

# Optional verification target: docker build --target test .
FROM build AS test
RUN apt-get update && apt-get install -y --no-install-recommends python3-pip \
    && rm -rf /var/lib/apt/lists/*
COPY tests/ tests/
COPY CAR-can_AZE0.dbc ./
RUN python3 -m pip install --no-cache-dir -r tests/requirements.txt && \
    source /opt/ros/humble/setup.bash && source /ws/install/setup.bash && \
    ROS_LOCALHOST_ONLY=1 ROS_DOMAIN_ID=177 RMW_IMPLEMENTATION=rmw_cyclonedds_cpp \
      python3 -m unittest discover -s tests -v

FROM runtime-base AS runtime
WORKDIR /ws
COPY --from=build /ws/install/ /ws/install/
COPY CAR-can_AZE0.dbc /ws/CAR-can_AZE0.dbc
COPY docker/entrypoint.sh /entrypoint.sh
COPY start_vehicle_can.sh /ws/start_vehicle_can.sh
RUN chmod +x /entrypoint.sh /ws/start_vehicle_can.sh
ENV CAN_INTERFACE=can1 \
    CONFIGURE_CAN=0 \
    VEHICLE_NAMESPACE=car \
    ROS_DOMAIN_ID=0 \
    ROS_LOCALHOST_ONLY=0 \
    RMW_IMPLEMENTATION=rmw_cyclonedds_cpp \
    PYTHONUNBUFFERED=1
STOPSIGNAL SIGINT
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]
