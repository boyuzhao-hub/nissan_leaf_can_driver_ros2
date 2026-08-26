std_msgs/Header header

# Reception time of each contributing CAN frame
builtin_interfaces/Time shifter_stamp
builtin_interfaces/Time transmission_stamp
builtin_interfaces/Time motor_stamp
builtin_interfaces/Time regen_request_stamp
builtin_interfaces/Time applied_regen_stamp

# Powertrain and torque
# Raw DBC value: 0xAA Park/Neutral, 0xBB Drive, 0x99 Reverse
uint8 shifter_position
float64 transmission_output_rpm
float64 transmission_input_rpm
float64 cruise_speed_request_kph
float64 motor_amp
float64 motor_amp_alternative
float64 throttle_position
float64 target_regen_braking_torque_request
float64 braking_force
float64 applied_regen_braking_regen_torque
