"""Independent DBC-to-ROS mapping used by the verification suite."""
from pathlib import Path

import cantools

ROOT = Path(__file__).resolve().parents[1]
DBC = ROOT / 'CAR-can_AZE0.dbc'
# Vector's independent-signal placeholder contains overlapping definitions.
# Only that placeholder needs relaxed loading; tested messages are strict below.
DATABASE = cantools.database.load_file(str(DBC), strict=False)

# CAN ID: [(topic, source timestamp field, {ROS field: DBC signal})]
MAPPING = {
    0x002: [('steering', None, {
        'steering_angle': 'SteeringAngle',
        'steering_angle_rate': 'SteeringAngleChangeRate'})],
    0x174: [('powertrain', 'shifter_stamp', {
        'shifter_position': 'ShifterPosition'})],
    0x176: [('powertrain', 'transmission_stamp', {
        'transmission_output_rpm': 'TmOutputRevs_abs',
        'transmission_input_rpm': 'TmInputRevs_abs',
        'cruise_speed_request_kph': 'AscdSpeedRequest'})],
    0x180: [('powertrain', 'motor_stamp', {
        'motor_amp': 'MotorAmp', 'motor_amp_alternative': 'MotorAmpAlternative',
        'throttle_position': 'ThrottlePosition'})],
    0x1CA: [('brake', 'pressure_stamp', {
        'brake_pressure1': 'BrakePressure1', 'brake_pressure2': 'BrakePressure2',
        'brake_pressure3': 'BrakePressure3', 'brake_pressure4': 'BrakePressure4',
        'regen_braking': 'RegenBraking'})],
    0x1CB: [('powertrain', 'regen_request_stamp', {
        'target_regen_braking_torque_request': 'TargetRegenBraking_TorqueRequest',
        'braking_force': 'BrakingForce'})],
    0x1D5: [('powertrain', 'applied_regen_stamp', {
        'applied_regen_braking_regen_torque': 'AppliedRegenBraking_RegenTorque'})],
    0x280: [('speed', 'cluster_speed_stamp', {
        'vehicle_speed_cluster': 'VehicleSpeedCluster'})],
    0x284: [('speed', 'front_wheel_speed_stamp', {
        'wheel_speed_fr': 'Wheel_Speed_FR', 'wheel_speed_fl': 'Wheel_Speed_FL',
        'vehicle_speed_from_abs': 'VehicleSpeedFromABS'})],
    0x285: [('speed', 'rear_wheel_speed_stamp', {
        'wheel_speed_rr': 'Wheel_Speed_RR', 'wheel_speed_rl': 'Wheel_Speed_RL'})],
    0x354: [
        ('brake', 'esp_status_stamp', {'esp_disabled': 'ESP_Disabled'}),
        ('speed', 'abs_speed_stamp', {'vehicle_speed_abs_pulses': 'VehicleSpeedABS'})],
    0x355: [('speed', 'vcm_speed_stamp', {
        'vehicle_speed_to_vcm': 'VehicleSpeedToVCM',
        'vehicle_speed_to_vcm2': 'VehicleSpeedToVCM2',
        'cluster_units_selected': 'ClusterUnitsSelected',
        'cluster_odometer_units': 'ClusterOdometerUnits'})],
    0x5C5: [('brake', 'parking_brake_stamp', {
        'parking_brake_status': 'ParkingBrakeStatus'})],
}


def message(can_id):
    result = DATABASE.get_message_by_frame_id(can_id)
    result.refresh(strict=True)
    return result
