std_msgs/Header header

# Reception time of each contributing CAN frame
builtin_interfaces/Time cluster_speed_stamp
builtin_interfaces/Time front_wheel_speed_stamp
builtin_interfaces/Time rear_wheel_speed_stamp
builtin_interfaces/Time abs_speed_stamp
builtin_interfaces/Time vcm_speed_stamp

# Speed and wheel sensors
float64 vehicle_speed_cluster
float64 vehicle_speed_from_abs
# Raw x354 VehicleSpeedABS signal; the DBC unit is pulses, not a speed unit
float64 vehicle_speed_abs_pulses
float64 vehicle_speed_to_vcm
float64 vehicle_speed_to_vcm2
float64 wheel_speed_fr
float64 wheel_speed_fl
float64 wheel_speed_rr
float64 wheel_speed_rl

# Cluster display units
uint8 cluster_units_selected
uint8 cluster_odometer_units
