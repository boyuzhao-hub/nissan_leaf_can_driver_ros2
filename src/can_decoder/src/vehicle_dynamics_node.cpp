#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <can_msgs/msg/frame.hpp>
#include <nissan_leaf_msgs/msg/vehicle_dynamics.hpp>
#include <nissan_leaf_msgs/msg/steering_angle.hpp>
#include <nissan_leaf_msgs/msg/powertrain.hpp>
#include <nissan_leaf_msgs/msg/brake.hpp>
#include <nissan_leaf_msgs/msg/speed.hpp>
#include "car_can_aze0.h"

using std::placeholders::_1;

class VehicleDynamicsNode : public rclcpp::Node
{
public:
  VehicleDynamicsNode()
  : Node("vehicle_dynamics_node")
  {
    can_sub_ = create_subscription<can_msgs::msg::Frame>(
      "can_rx",
      10,
      std::bind(&VehicleDynamicsNode::on_can_frame, this, _1)
    );

    steering_pub_ = create_publisher<nissan_leaf_msgs::msg::SteeringAngle>(
      "steering",
      10
    );

    powertrain_pub_ = create_publisher<nissan_leaf_msgs::msg::Powertrain>(
      "powertrain",
      10
    );

    brake_pub_ = create_publisher<nissan_leaf_msgs::msg::Brake>(
      "brake",
      10
    );

    speed_pub_ = create_publisher<nissan_leaf_msgs::msg::Speed>(
      "speed",
      10
    );
  }

private:
  void on_can_frame(const can_msgs::msg::Frame::SharedPtr msg)
  {
    if (msg->is_error || msg->is_rtr) {
      return;
    }

    const uint8_t *data = msg->data.data();
    size_t dlc = msg->dlc;

    switch (msg->id) {
      case CAR_CAN_AZE0_X002_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X002_LENGTH) {
          car_can_aze0_x002_t can_msg;
          if (car_can_aze0_x002_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::SteeringAngle smsg;
            smsg.header.stamp = now();
            smsg.header.frame_id = "steering";
            smsg.steering_angle = car_can_aze0_x002_steering_angle_decode(can_msg.steering_angle);
            smsg.steering_angle_rate = car_can_aze0_x002_steering_angle_change_rate_decode(can_msg.steering_angle_change_rate);
            steering_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X174_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X174_LENGTH) {
          car_can_aze0_x174_t can_msg;
          if (car_can_aze0_x174_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Powertrain pmsg;
            pmsg.header.stamp = now();
            pmsg.header.frame_id = "powertrain";
            // shifter position currently stored in powertrain as a uint8 field if needed
            // leave motor fields unchanged here
            powertrain_pub_->publish(pmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X176_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X176_LENGTH) {
          car_can_aze0_x176_t can_msg;
          if (car_can_aze0_x176_unpack(&can_msg, data, dlc) == 0) {
            // ASCD (cruise) speed request forwarded on powertrain
            nissan_leaf_msgs::msg::Powertrain pmsg;
            pmsg.header.stamp = now();
            pmsg.header.frame_id = "powertrain";
            powertrain_pub_->publish(pmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X180_ECM_TORQUE_CONTROL_RN1_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X180_ECM_TORQUE_CONTROL_RN1_LENGTH) {
          car_can_aze0_x180_ecm_torque_control_rn1_t can_msg;
          if (car_can_aze0_x180_ecm_torque_control_rn1_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Powertrain pmsg;
            pmsg.header.stamp = now();
            pmsg.header.frame_id = "powertrain";
            pmsg.motor_amp = car_can_aze0_x180_ecm_torque_control_rn1_motor_amp_decode(can_msg.motor_amp);
            pmsg.motor_amp_alternative = car_can_aze0_x180_ecm_torque_control_rn1_motor_amp_alternative_decode(can_msg.motor_amp_alternative);
            pmsg.throttle_position = car_can_aze0_x180_ecm_torque_control_rn1_throttle_position_decode(can_msg.throttle_position);
            powertrain_pub_->publish(pmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X1_CA_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_CA_LENGTH) {
          car_can_aze0_x1_ca_t can_msg;
          if (car_can_aze0_x1_ca_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Brake bmsg;
            bmsg.header.stamp = now();
            bmsg.header.frame_id = "brake";
            bmsg.brake_pressure1 = car_can_aze0_x1_ca_brake_pressure1_decode(can_msg.brake_pressure1);
            bmsg.brake_pressure2 = car_can_aze0_x1_ca_brake_pressure2_decode(can_msg.brake_pressure2);
            bmsg.brake_pressure3 = car_can_aze0_x1_ca_brake_pressure3_decode(can_msg.brake_pressure3);
            bmsg.brake_pressure4 = car_can_aze0_x1_ca_brake_pressure4_decode(can_msg.brake_pressure4);
            bmsg.regen_braking = car_can_aze0_x1_ca_regen_braking_decode(can_msg.regen_braking);
            brake_pub_->publish(bmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X1_CB_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_CB_LENGTH) {
          car_can_aze0_x1_cb_t can_msg;
          if (car_can_aze0_x1_cb_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Powertrain pmsg;
            pmsg.header.stamp = now();
            pmsg.header.frame_id = "powertrain";
            pmsg.target_regen_braking_torque_request = car_can_aze0_x1_cb_target_regen_braking_torque_request_decode(can_msg.target_regen_braking_torque_request);
            pmsg.braking_force = car_can_aze0_x1_cb_braking_force_decode(can_msg.braking_force);
            powertrain_pub_->publish(pmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X1_D5_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_D5_LENGTH) {
          car_can_aze0_x1_d5_t can_msg;
          if (car_can_aze0_x1_d5_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Powertrain pmsg;
            pmsg.header.stamp = now();
            pmsg.header.frame_id = "powertrain";
            pmsg.applied_regen_braking_regen_torque = car_can_aze0_x1_d5_applied_regen_braking_regen_torque_decode(can_msg.applied_regen_braking_regen_torque);
            powertrain_pub_->publish(pmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X280_CLUSTER_BASIC_INFO_1_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X280_CLUSTER_BASIC_INFO_1_LENGTH) {
          car_can_aze0_x280_cluster_basic_info_1_t can_msg;
          if (car_can_aze0_x280_cluster_basic_info_1_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Speed smsg;
            smsg.header.stamp = now();
            smsg.header.frame_id = "speed";
            smsg.vehicle_speed_cluster = car_can_aze0_x280_cluster_basic_info_1_vehicle_speed_cluster_decode(can_msg.vehicle_speed_cluster);
            speed_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X284_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X284_LENGTH) {
          car_can_aze0_x284_t can_msg;
          if (car_can_aze0_x284_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Speed smsg;
            smsg.header.stamp = now();
            smsg.header.frame_id = "speed";
            smsg.wheel_speed_fr = car_can_aze0_x284_wheel_speed_fr_decode(can_msg.wheel_speed_fr);
            smsg.wheel_speed_fl = car_can_aze0_x284_wheel_speed_fl_decode(can_msg.wheel_speed_fl);
            smsg.vehicle_speed_from_abs = car_can_aze0_x284_vehicle_speed_from_abs_decode(can_msg.vehicle_speed_from_abs);
            speed_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X285_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X285_LENGTH) {
          car_can_aze0_x285_t can_msg;
          if (car_can_aze0_x285_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Speed smsg;
            smsg.header.stamp = now();
            smsg.header.frame_id = "speed";
            smsg.wheel_speed_rr = car_can_aze0_x285_wheel_speed_rr_decode(can_msg.wheel_speed_rr);
            smsg.wheel_speed_rl = car_can_aze0_x285_wheel_speed_rl_decode(can_msg.wheel_speed_rl);
            speed_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X354_BRAKE_GENERAL_DATA_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X354_BRAKE_GENERAL_DATA_LENGTH) {
          car_can_aze0_x354_brake_general_data_t can_msg;
          if (car_can_aze0_x354_brake_general_data_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Brake bmsg;
            bmsg.header.stamp = now();
            bmsg.header.frame_id = "brake";
            bmsg.regen_braking = 0.0;
            bmsg.esp_disabled = can_msg.esp_disabled != 0;
            brake_pub_->publish(bmsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X355_CLUSTER_BASIC_INFO_2_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X355_CLUSTER_BASIC_INFO_2_LENGTH) {
          car_can_aze0_x355_cluster_basic_info_2_t can_msg;
          if (car_can_aze0_x355_cluster_basic_info_2_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Speed smsg;
            smsg.header.stamp = now();
            smsg.header.frame_id = "speed";
            smsg.vehicle_speed_to_vcm = car_can_aze0_x355_cluster_basic_info_2_vehicle_speed_to_vcm_decode(can_msg.vehicle_speed_to_vcm);
            smsg.vehicle_speed_to_vcm2 = car_can_aze0_x355_cluster_basic_info_2_vehicle_speed_to_vcm2_decode(can_msg.vehicle_speed_to_vcm2);
            smsg.cluster_units_selected = can_msg.cluster_units_selected;
            smsg.cluster_odometer_units = can_msg.cluster_odometer_units;
            speed_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X5_C5_CLUSTER_GENERAL_STATUS_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X5_C5_CLUSTER_GENERAL_STATUS_LENGTH) {
          car_can_aze0_x5_c5_cluster_general_status_t can_msg;
          if (car_can_aze0_x5_c5_cluster_general_status_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::Brake bmsg;
            bmsg.header.stamp = now();
            bmsg.header.frame_id = "brake";
            bmsg.parking_brake_status = can_msg.parking_brake_status != 0;
            brake_pub_->publish(bmsg);
          }
        }
        break;

      default:
        return;
    }

    return;
  }

  rclcpp::Subscription<can_msgs::msg::Frame>::SharedPtr can_sub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::SteeringAngle>::SharedPtr steering_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Powertrain>::SharedPtr powertrain_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Brake>::SharedPtr brake_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Speed>::SharedPtr speed_pub_;
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<VehicleDynamicsNode>());
  rclcpp::shutdown();
  return 0;
}
