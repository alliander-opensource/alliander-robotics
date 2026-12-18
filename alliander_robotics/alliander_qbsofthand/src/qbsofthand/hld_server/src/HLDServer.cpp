// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "HLDServer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <stdexcept>

HLDServer::HLDServer(rclcpp::Node::SharedPtr lld_node, bool init_soft_hand)
    : Node("hld_server"),
      joint_position_lower_(0.0),
      joint_position_upper_(1.0),
      lld_node_(std::move(lld_node)),
      qbsoft_hand_(nullptr) {
  this->declare_parameter<bool>("simulation", false);
  const bool publish_joint_states =
      this->declare_parameter<bool>("publish_joint_states", false);
  const std::string joint_state_topic = this->declare_parameter<std::string>(
      "joint_state_topic", "/fer_gripper/joint_states");
  joint_position_lower_ =
      this->declare_parameter<double>("joint_position_lower", 0.1236);
  joint_position_upper_ =
      this->declare_parameter<double>("joint_position_upper", 1.0);
  if (publish_joint_states) {
    if (!std::isfinite(joint_position_lower_) ||
        !std::isfinite(joint_position_upper_) ||
        joint_position_upper_ <= joint_position_lower_) {
      throw std::invalid_argument(
          "Hand joint position limits must be finite and increasing.");
    }
    joint_state_publisher_ =
        this->create_publisher<sensor_msgs::msg::JointState>(joint_state_topic,
                                                             10);
    joint_state_timer_ = this->create_wall_timer(
        std::chrono::milliseconds(100),
        std::bind(&HLDServer::publish_joint_state, this));
  }
  init_qbsofthand_srv_ =
      this->create_service<hld_interfaces::srv::InitQBSoftHand>(
          "init_qbsofthand",
          [this](const std::shared_ptr<
                     hld_interfaces::srv::InitQBSoftHand::Request>& request,
                 const std::shared_ptr<
                     hld_interfaces::srv::InitQBSoftHand::Response>& response) {
            init_qbsofthand_callback(request, response);
          });

  set_closure_srv_ = this->create_service<hld_interfaces::srv::SetClosure>(
      "set_closure",
      [this](const std::shared_ptr<hld_interfaces::srv::SetClosure::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::SetClosure::Response>&
                 response) { set_closure_callback(request, response); });

  set_queue_srv_ = this->create_service<hld_interfaces::srv::SetQueue>(
      "set_queue",
      [this](const std::shared_ptr<hld_interfaces::srv::SetQueue::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::SetQueue::Response>&
                 response) { set_queue_callback(request, response); });

  is_initialized_srv_ =
      this->create_service<hld_interfaces::srv::IsInitialized>(
          "is_initialized",
          [this](const std::shared_ptr<
                     hld_interfaces::srv::IsInitialized::Request>& request,
                 const std::shared_ptr<
                     hld_interfaces::srv::IsInitialized::Response>& response) {
            is_initialized_callback(request, response);
          });

  get_position_srv_ = this->create_service<hld_interfaces::srv::GetPosition>(
      "get_position",
      [this](const std::shared_ptr<hld_interfaces::srv::GetPosition::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::GetPosition::Response>&
                 response) { get_position_callback(request, response); });

  get_current_srv_ = this->create_service<hld_interfaces::srv::GetCurrent>(
      "get_current",
      [this](const std::shared_ptr<hld_interfaces::srv::GetCurrent::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::GetCurrent::Response>&
                 response) { get_current_callback(request, response); });

  get_velocity_srv_ = this->create_service<hld_interfaces::srv::GetVelocity>(
      "get_velocity",
      [this](const std::shared_ptr<hld_interfaces::srv::GetVelocity::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::GetVelocity::Response>&
                 response) { get_velocity_callback(request, response); });

  emergency_stop_srv_ =
      this->create_service<hld_interfaces::srv::EmergencyStop>(
          "emergency_stop",
          [this](const std::shared_ptr<
                     hld_interfaces::srv::EmergencyStop::Request>& request,
                 const std::shared_ptr<
                     hld_interfaces::srv::EmergencyStop::Response>& response) {
            emergency_stop_callback(request, response);
          });

  is_holding_srv_ = this->create_service<hld_interfaces::srv::IsHolding>(
      "is_holding",
      [this](const std::shared_ptr<hld_interfaces::srv::IsHolding::Request>&
                 request,
             const std::shared_ptr<hld_interfaces::srv::IsHolding::Response>&
                 response) { is_holding_callback(request, response); });

  if (!init_soft_hand) {
    RCLCPP_INFO(this->get_logger(),
                "Initialization of qbSoftHand skipped as per command line "
                "argument.");
  } else {
    RCLCPP_INFO(this->get_logger(),
                "Initializing qbSoftHand as per command line argument.");
    auto request =
        std::make_shared<hld_interfaces::srv::InitQBSoftHand::Request>();
    request->device_name = "/dev/ttyACM0";  // Default device name
    request->baud_rate = 115200;            // Default baud rate
    auto response =
        std::make_shared<hld_interfaces::srv::InitQBSoftHand::Response>();
    init_qbsofthand_callback(request, response);
    if (!response->success) {
      throw std::runtime_error("Failed to initialize qbSoftHand: " +
                               response->message);
    }
  }
}

void HLDServer::publish_joint_state() {
  if (!joint_state_publisher_ || !qbsoft_hand_) {
    return;
  }

  try {
    const double measured_percent =
        std::clamp(qbsoft_hand_->get_position(), 0.0, 100.0);
    sensor_msgs::msg::JointState message;
    message.header.stamp = this->now();
    message.name = {"qbhand_synergy_joint"};
    message.position = {joint_position_lower_ +
                        (measured_percent / 100.0) *
                            (joint_position_upper_ - joint_position_lower_)};
    joint_state_publisher_->publish(message);
  } catch (const std::exception& e) {
    RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 5000,
                         "Could not publish measured hand joint state: %s",
                         e.what());
  }
}

void HLDServer::init_qbsofthand_callback(
    const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request>&
        request,
    const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Response>&
        response) {
  if (!state_machine_.validate_event(Event::INIT_QBSOFTHAND)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    auto state_callback = [this](const HandState& state) {
      state_machine_.update_state(state);
    };

    const bool simulation = this->get_parameter("simulation").as_bool();
    if (simulation) {
      if (!lld_node_) {
        throw std::runtime_error("Simulation requested but no LLD node given");
      }
      RCLCPP_INFO(this->get_logger(), "Initializing simulation LLD");
      qbsoft_hand_ =
          std::make_unique<LLDQBSoftHandSimulation>(lld_node_, state_callback);
    } else {
      RCLCPP_INFO(this->get_logger(), "Initializing serial LLD");
      qbsoft_hand_ = std::make_unique<LLDQBSoftHandSerial>(
          request->device_name, request->baud_rate, state_callback);
    }

    qbsoft_hand_->set_queueing(false);  // Disable queueing by default
    state_machine_.update_state(HandState::INITIALIZING);

    // Test sequence
    qbsoft_hand_->set_closure(0.0, 12.5, 62.5);
    qbsoft_hand_->wait_for_target_reached(0.5, 10.0);
    qbsoft_hand_->set_closure(100.0, 12.5, 62.5);
    qbsoft_hand_->wait_for_target_reached(0.5, 10.0);
    qbsoft_hand_->set_closure(0.0, 12.5, 62.5);
    qbsoft_hand_->wait_for_target_reached(0.5, 10.0);

    qbsoft_hand_->set_queueing(false);  // Disable queueing by default
    state_machine_.update_state(HandState::INITIALIZING);

    response->success = true;
    response->message = "Initialization successful.";

    RCLCPP_INFO(this->get_logger(),
                "Initialization request processed successfully.");
    state_machine_.update_state(HandState::IDLE);

  } catch (const std::exception& e) {
    response->success = false;
    response->message = "Initialization failed. " + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}

void HLDServer::is_holding_callback(
    const std::shared_ptr<hld_interfaces::srv::IsHolding::Request>&,
    const std::shared_ptr<hld_interfaces::srv::IsHolding::Response>& response)
    const {
  if (!state_machine_.validate_event(Event::IS_HOLDING)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    bool is_holding = qbsoft_hand_->is_holding_something();
    response->success = true;
    response->is_holding = is_holding;
    response->message = "Holding status retrieved successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Is holding request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->is_holding = false;
    response->message =
        "Failed to retrieve holding status." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->is_holding ? "true" : "false");
  }
}

void HLDServer::set_closure_callback(
    const std::shared_ptr<hld_interfaces::srv::SetClosure::Request>& request,
    const std::shared_ptr<hld_interfaces::srv::SetClosure::Response>&
        response) {
  if (!state_machine_.validate_event(Event::SET_CLOSURE)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    const int8_t result = qbsoft_hand_->set_closure(
        request->closure, request->velocity, request->current);
    RCLCPP_ERROR(this->get_logger(), "%d", result);
    if (result <= -1) {
      response->success = false;
      response->message =
          "Failed to set closure: Out of range value(s). Position must be "
          "between 0.0 and 100.0, velocity between 12.5 and 100.0, and current "
          "between 62.5 and 100.0.";
      RCLCPP_ERROR(this->get_logger(), "%s", response->message.c_str());
      return;
    }

    state_machine_.update_state(HandState::MOVING);
    response->success = true;
    response->message = "Closure set successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Set closure request processed successfully.");

  } catch (const std::exception& e) {
    RCLCPP_ERROR(this->get_logger(), "catch");
    response->success = false;
    response->message = "Failed to set closure." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s", response->message.c_str());
  }
}

void HLDServer::set_queue_callback(
    const std::shared_ptr<hld_interfaces::srv::SetQueue::Request>& request,
    const std::shared_ptr<hld_interfaces::srv::SetQueue::Response>& response)
    const {
  if (!state_machine_.validate_event(Event::SET_QUEUE)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    qbsoft_hand_->set_queueing(request->queueing);
    response->success = true;
    response->message = "Queue set successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Set queue request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->message = "Failed to set queue." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}

void HLDServer::is_initialized_callback(
    const std::shared_ptr<hld_interfaces::srv::IsInitialized::Request>&,
    const std::shared_ptr<hld_interfaces::srv::IsInitialized::Response>&
        response) const {
  if (!state_machine_.validate_event(Event::IS_INITIALIZED)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    bool is_initialized = qbsoft_hand_->is_initialized();
    response->success = true;
    response->is_initialized = is_initialized;
    response->message = "Initialization retrieved successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Is initialized request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->is_initialized = false;
    response->message =
        "Failed to retrieve initialization status." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->is_initialized ? "true" : "false");
  }
}

void HLDServer::get_position_callback(
    const std::shared_ptr<hld_interfaces::srv::GetPosition::Request>&,
    const std::shared_ptr<hld_interfaces::srv::GetPosition::Response>& response)
    const {
  if (!state_machine_.validate_event(Event::GET_POSITION)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    double position = qbsoft_hand_->get_position();
    std::cout << "position: " << position << std::endl;
    response->success = true;
    response->position = position;
    response->message = "Position retrieved successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Get position request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->position = 0.0;
    response->message = "Failed to retrieve position." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}

void HLDServer::get_current_callback(
    const std::shared_ptr<hld_interfaces::srv::GetCurrent::Request>&,
    const std::shared_ptr<hld_interfaces::srv::GetCurrent::Response>& response)
    const {
  if (!state_machine_.validate_event(Event::GET_CURRENT)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    double current = qbsoft_hand_->get_current();
    response->success = true;
    response->current = current;
    response->message = "Current retrieved successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Get current request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->current = 0.0;
    response->message = "Failed to retrieve current." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}

void HLDServer::get_velocity_callback(
    const std::shared_ptr<hld_interfaces::srv::GetVelocity::Request>&,
    const std::shared_ptr<hld_interfaces::srv::GetVelocity::Response>& response)
    const {
  if (!state_machine_.validate_event(Event::GET_VELOCITY)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    double velocity = qbsoft_hand_->get_velocity();
    response->success = true;
    response->velocity = velocity;  // Replace with actual velocity
    response->message = "Velocity retrieved successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Get velocity request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->velocity = 0.0;
    response->message = "Failed to retrieve velocity." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}

void HLDServer::emergency_stop_callback(
    const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request>&,
    const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Response>&
        response) {
  if (!state_machine_.validate_event(Event::STOP)) {
    response->success = false;
    response->message = "Event not possible in current state";
    RCLCPP_ERROR(this->get_logger(), "Event not possible in current state");
    return;
  }
  try {
    qbsoft_hand_->stop();
    state_machine_.update_state(HandState::EMERGENCY_STOP);
    response->success = true;
    response->message = "Emergency stop executed successfully.";
    RCLCPP_INFO(this->get_logger(),
                "Emergency stop request processed successfully.");
  } catch (const std::exception& e) {
    response->success = false;
    response->message =
        "Failed to execute emergency stop." + std::string(e.what());
    RCLCPP_ERROR(this->get_logger(), "%s",
                 response->success ? "true" : "false");
  }
}
