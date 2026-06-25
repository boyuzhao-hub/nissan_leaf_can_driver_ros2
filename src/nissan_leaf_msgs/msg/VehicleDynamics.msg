std_msgs/Header header

# Steering and driver controls
float64 steering_angle
float64 steering_angle_change_rate
uint8 shifter_position
uint8 ascd_speed_request

# Powertrain and torque
float64 motor_amp
float64 motor_amp_alternative
float64 throttle_position
float64 target_regen_braking_torque_request
float64 braking_force
float64 applied_regen_braking_regen_torque

# Brake system
float64 brake_pressure1
float64 brake_pressure2
float64 brake_pressure3
float64 brake_pressure4
float64 regen_braking
bool esp_disabled
bool parking_brake_status

# Speed and wheel sensors
float64 vehicle_speed_cluster
float64 wheel_speed_fr
float64 wheel_speed_fl
float64 wheel_speed_rr
float64 wheel_speed_rl
float64 vehicle_speed_from_abs
float64 vehicle_speed_abs
float64 vehicle_speed_to_vcm
float64 vehicle_speed_to_vcm2

# Cluster display units
uint8 cluster_units_selected
uint8 cluster_odometer_units
