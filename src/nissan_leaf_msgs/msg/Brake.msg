std_msgs/Header header

# Reception time of each contributing CAN frame
builtin_interfaces/Time pressure_stamp
builtin_interfaces/Time esp_status_stamp
builtin_interfaces/Time parking_brake_stamp

# Brake system
# The DBC gives scale 1 and no physical units for these five values.
float64 brake_pressure1
float64 brake_pressure2
float64 brake_pressure3
float64 brake_pressure4
float64 regen_braking
bool esp_disabled
bool parking_brake_status
