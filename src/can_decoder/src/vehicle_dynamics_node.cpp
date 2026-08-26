#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <can_msgs/msg/frame.hpp>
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
    if (msg->is_error || msg->is_rtr || msg->is_extended) {
      return;
    }

    const uint8_t * data = msg->data.data();
    size_t dlc = msg->dlc;
    auto source_stamp = msg->header.stamp;
    if (source_stamp.sec == 0 && source_stamp.nanosec == 0) {
      source_stamp = now();
    }
    powertrain_msg_.header.stamp = source_stamp;
    brake_msg_.header.stamp = source_stamp;
    speed_msg_.header.stamp = source_stamp;

    switch (msg->id) {
      case CAR_CAN_AZE0_X002_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X002_LENGTH) {
          car_can_aze0_x002_t can_msg;
          if (car_can_aze0_x002_unpack(&can_msg, data, dlc) == 0) {
            nissan_leaf_msgs::msg::SteeringAngle smsg;
            smsg.header.stamp = source_stamp;
            smsg.header.frame_id = "steering";
            smsg.steering_angle = car_can_aze0_x002_steering_angle_decode(can_msg.steering_angle);
            smsg.steering_angle_rate =
              car_can_aze0_x002_steering_angle_change_rate_decode(
              can_msg.steering_angle_change_rate);
            steering_pub_->publish(smsg);
          }
        }
        break;

      case CAR_CAN_AZE0_X174_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X174_LENGTH) {
          car_can_aze0_x174_t can_msg;
          if (car_can_aze0_x174_unpack(&can_msg, data, dlc) == 0) {
            powertrain_msg_.shifter_stamp = source_stamp;
            powertrain_msg_.shifter_position = can_msg.shifter_position;
            publish_powertrain();
          }
        }
        break;

      case CAR_CAN_AZE0_X176_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X176_LENGTH) {
          car_can_aze0_x176_t can_msg;
          if (car_can_aze0_x176_unpack(&can_msg, data, dlc) == 0) {
            powertrain_msg_.transmission_stamp = source_stamp;
            powertrain_msg_.transmission_output_rpm =
              car_can_aze0_x176_tm_output_revs_abs_decode(can_msg.tm_output_revs_abs);
            powertrain_msg_.transmission_input_rpm =
              car_can_aze0_x176_tm_input_revs_abs_decode(can_msg.tm_input_revs_abs);
            powertrain_msg_.cruise_speed_request_kph =
              car_can_aze0_x176_ascd_speed_request_decode(can_msg.ascd_speed_request);
            publish_powertrain();
          }
        }
        break;

      case CAR_CAN_AZE0_X180_ECM_TORQUE_CONTROL_RN1_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X180_ECM_TORQUE_CONTROL_RN1_LENGTH) {
          car_can_aze0_x180_ecm_torque_control_rn1_t can_msg;
          if (car_can_aze0_x180_ecm_torque_control_rn1_unpack(&can_msg, data, dlc) == 0) {
            powertrain_msg_.motor_stamp = source_stamp;
            powertrain_msg_.motor_amp =
              car_can_aze0_x180_ecm_torque_control_rn1_motor_amp_decode(can_msg.motor_amp);
            powertrain_msg_.motor_amp_alternative =
              car_can_aze0_x180_ecm_torque_control_rn1_motor_amp_alternative_decode(
              can_msg.motor_amp_alternative);
            powertrain_msg_.throttle_position =
              car_can_aze0_x180_ecm_torque_control_rn1_throttle_position_decode(
              can_msg.throttle_position);
            publish_powertrain();
          }
        }
        break;

      case CAR_CAN_AZE0_X1_CA_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_CA_LENGTH) {
          car_can_aze0_x1_ca_t can_msg;
          if (car_can_aze0_x1_ca_unpack(&can_msg, data, dlc) == 0) {
            brake_msg_.pressure_stamp = source_stamp;
            brake_msg_.brake_pressure1 =
              car_can_aze0_x1_ca_brake_pressure1_decode(can_msg.brake_pressure1);
            brake_msg_.brake_pressure2 =
              car_can_aze0_x1_ca_brake_pressure2_decode(can_msg.brake_pressure2);
            brake_msg_.brake_pressure3 =
              car_can_aze0_x1_ca_brake_pressure3_decode(can_msg.brake_pressure3);
            brake_msg_.brake_pressure4 =
              car_can_aze0_x1_ca_brake_pressure4_decode(can_msg.brake_pressure4);
            brake_msg_.regen_braking =
              car_can_aze0_x1_ca_regen_braking_decode(can_msg.regen_braking);
            publish_brake();
          }
        }
        break;

      case CAR_CAN_AZE0_X1_CB_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_CB_LENGTH) {
          car_can_aze0_x1_cb_t can_msg;
          if (car_can_aze0_x1_cb_unpack(&can_msg, data, dlc) == 0) {
            powertrain_msg_.regen_request_stamp = source_stamp;
            powertrain_msg_.target_regen_braking_torque_request =
              car_can_aze0_x1_cb_target_regen_braking_torque_request_decode(
              can_msg.target_regen_braking_torque_request);
            powertrain_msg_.braking_force =
              car_can_aze0_x1_cb_braking_force_decode(can_msg.braking_force);
            publish_powertrain();
          }
        }
        break;

      case CAR_CAN_AZE0_X1_D5_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X1_D5_LENGTH) {
          car_can_aze0_x1_d5_t can_msg;
          if (car_can_aze0_x1_d5_unpack(&can_msg, data, dlc) == 0) {
            powertrain_msg_.applied_regen_stamp = source_stamp;
            powertrain_msg_.applied_regen_braking_regen_torque =
              car_can_aze0_x1_d5_applied_regen_braking_regen_torque_decode(
              can_msg.applied_regen_braking_regen_torque);
            publish_powertrain();
          }
        }
        break;

      case CAR_CAN_AZE0_X280_CLUSTER_BASIC_INFO_1_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X280_CLUSTER_BASIC_INFO_1_LENGTH) {
          car_can_aze0_x280_cluster_basic_info_1_t can_msg;
          if (car_can_aze0_x280_cluster_basic_info_1_unpack(&can_msg, data, dlc) == 0) {
            speed_msg_.cluster_speed_stamp = source_stamp;
            speed_msg_.vehicle_speed_cluster =
              car_can_aze0_x280_cluster_basic_info_1_vehicle_speed_cluster_decode(
              can_msg.vehicle_speed_cluster);
            publish_speed();
          }
        }
        break;

      case CAR_CAN_AZE0_X284_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X284_LENGTH) {
          car_can_aze0_x284_t can_msg;
          if (car_can_aze0_x284_unpack(&can_msg, data, dlc) == 0) {
            speed_msg_.front_wheel_speed_stamp = source_stamp;
            speed_msg_.wheel_speed_fr =
              car_can_aze0_x284_wheel_speed_fr_decode(can_msg.wheel_speed_fr);
            speed_msg_.wheel_speed_fl =
              car_can_aze0_x284_wheel_speed_fl_decode(can_msg.wheel_speed_fl);
            speed_msg_.vehicle_speed_from_abs =
              car_can_aze0_x284_vehicle_speed_from_abs_decode(can_msg.vehicle_speed_from_abs);
            publish_speed();
          }
        }
        break;

      case CAR_CAN_AZE0_X285_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X285_LENGTH) {
          car_can_aze0_x285_t can_msg;
          if (car_can_aze0_x285_unpack(&can_msg, data, dlc) == 0) {
            speed_msg_.rear_wheel_speed_stamp = source_stamp;
            speed_msg_.wheel_speed_rr =
              car_can_aze0_x285_wheel_speed_rr_decode(can_msg.wheel_speed_rr);
            speed_msg_.wheel_speed_rl =
              car_can_aze0_x285_wheel_speed_rl_decode(can_msg.wheel_speed_rl);
            publish_speed();
          }
        }
        break;

      case CAR_CAN_AZE0_X354_BRAKE_GENERAL_DATA_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X354_BRAKE_GENERAL_DATA_LENGTH) {
          car_can_aze0_x354_brake_general_data_t can_msg;
          if (car_can_aze0_x354_brake_general_data_unpack(&can_msg, data, dlc) == 0) {
            brake_msg_.esp_status_stamp = source_stamp;
            brake_msg_.esp_disabled = can_msg.esp_disabled != 0;
            publish_brake();

            speed_msg_.abs_speed_stamp = source_stamp;
            speed_msg_.vehicle_speed_abs_pulses =
              car_can_aze0_x354_brake_general_data_vehicle_speed_abs_decode(
              can_msg.vehicle_speed_abs);
            publish_speed();
          }
        }
        break;

      case CAR_CAN_AZE0_X355_CLUSTER_BASIC_INFO_2_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X355_CLUSTER_BASIC_INFO_2_LENGTH) {
          car_can_aze0_x355_cluster_basic_info_2_t can_msg;
          if (car_can_aze0_x355_cluster_basic_info_2_unpack(&can_msg, data, dlc) == 0) {
            speed_msg_.vcm_speed_stamp = source_stamp;
            speed_msg_.vehicle_speed_to_vcm =
              car_can_aze0_x355_cluster_basic_info_2_vehicle_speed_to_vcm_decode(
              can_msg.vehicle_speed_to_vcm);
            speed_msg_.vehicle_speed_to_vcm2 =
              car_can_aze0_x355_cluster_basic_info_2_vehicle_speed_to_vcm2_decode(
              can_msg.vehicle_speed_to_vcm2);
            speed_msg_.cluster_units_selected = can_msg.cluster_units_selected;
            speed_msg_.cluster_odometer_units = can_msg.cluster_odometer_units;
            publish_speed();
          }
        }
        break;

      case CAR_CAN_AZE0_X5_C5_CLUSTER_GENERAL_STATUS_FRAME_ID:
        if (dlc == CAR_CAN_AZE0_X5_C5_CLUSTER_GENERAL_STATUS_LENGTH) {
          car_can_aze0_x5_c5_cluster_general_status_t can_msg;
          if (car_can_aze0_x5_c5_cluster_general_status_unpack(&can_msg, data, dlc) == 0) {
            brake_msg_.parking_brake_stamp = source_stamp;
            brake_msg_.parking_brake_status = can_msg.parking_brake_status != 0;
            publish_brake();
          }
        }
        break;

      default:
        return;
    }

    return;
  }

  void publish_powertrain()
  {
    powertrain_msg_.header.frame_id = "powertrain";
    powertrain_pub_->publish(powertrain_msg_);
  }

  void publish_brake()
  {
    brake_msg_.header.frame_id = "brake";
    brake_pub_->publish(brake_msg_);
  }

  void publish_speed()
  {
    speed_msg_.header.frame_id = "speed";
    speed_pub_->publish(speed_msg_);
  }

  rclcpp::Subscription<can_msgs::msg::Frame>::SharedPtr can_sub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::SteeringAngle>::SharedPtr steering_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Powertrain>::SharedPtr powertrain_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Brake>::SharedPtr brake_pub_;
  rclcpp::Publisher<nissan_leaf_msgs::msg::Speed>::SharedPtr speed_pub_;
  nissan_leaf_msgs::msg::Powertrain powertrain_msg_;
  nissan_leaf_msgs::msg::Brake brake_msg_;
  nissan_leaf_msgs::msg::Speed speed_msg_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<VehicleDynamicsNode>());
  rclcpp::shutdown();
  return 0;
}
