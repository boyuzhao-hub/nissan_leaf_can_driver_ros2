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
# Signed 12-bit values; the DBC does not specify a physical unit.
float64 motor_amp
float64 motor_amp_alternative
# DBC unit: percent
float64 throttle_position
# DBC unit: Nm
float64 target_regen_braking_torque_request
# DBC unit: N
float64 braking_force
# DBC unit: Nm
float64 applied_regen_braking_regen_torque
