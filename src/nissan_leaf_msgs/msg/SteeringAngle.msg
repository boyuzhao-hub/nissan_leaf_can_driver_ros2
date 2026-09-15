std_msgs/Header header

# Literal DBC definition: unsigned big-endian value in deci-degrees (ddeg).
# The DBC comment contradicts the definition about sign and byte order.
# Do not assume this is a signed angle in degrees or radians.
float64 steering_angle
# DBC scale 1; unit and time base are unspecified.
float64 steering_angle_rate
