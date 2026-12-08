// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "HLDClient.hpp"

#include <cmath>
#include <sstream>
#include <typeinfo>

HLDClient::HLDClient() : Node("hld_client") {
  init_qbsofthand_client_ =
      this->create_client<hld_interfaces::srv::InitQBSoftHand>(
          "init_qbsofthand");
  set_closure_client_ =
      this->create_client<hld_interfaces::srv::SetClosure>("set_closure");
  set_queue_client_ =
      this->create_client<hld_interfaces::srv::SetQueue>("set_queue");
  is_initialized_client_ =
      this->create_client<hld_interfaces::srv::IsInitialized>("is_initialized");
  get_position_client_ =
      this->create_client<hld_interfaces::srv::GetPosition>("get_position");
  get_current_client =
      this->create_client<hld_interfaces::srv::GetCurrent>("get_current");
  get_velocity_client_ =
      this->create_client<hld_interfaces::srv::GetVelocity>("get_velocity");
  emergency_stop_client_ =
      this->create_client<hld_interfaces::srv::EmergencyStop>("emergency_stop");
}

HLDClient::~HLDClient() {
  // Destructor implementation (if needed)
}

void HLDClient::run() {
  while (rclcpp::ok()) {
    std::cout << "> ";
    std::getline(std::cin, input_);

    const std::string command = input_.substr(0, input_.find(' '));

    switch (HandStateMachine::parse_command(command)) {
      case Event::EXIT:
        info_output(log_level::INFO, Event::EXIT, "Exiting the client.");
        return;
      case Event::INIT_QBSOFTHAND:
        handle_init_qbsofthand_command();
        break;
      case Event::SET_CLOSURE:
        handle_set_closure_command();
        break;
      case Event::SET_QUEUE:
        handle_set_queue_command();
        break;
      case Event::IS_INITIALIZED:
        handle_is_initialized_command();
        break;
      case Event::GET_POSITION:
        handle_get_position_command();
        break;
      case Event::GET_CURRENT:
        handle_get_current_command();
        break;
      case Event::GET_VELOCITY:
        handle_get_velocity_command();
        break;
      case Event::STOP:
        handle_emergency_stop_command();
        break;
      default:
        info_output(log_level::ERROR, Event::UNKNOWN,
                    state_machine_.get_all_events_info());
        break;
    }
  }
}

void HLDClient::handle_init_qbsofthand_command() {
  auto request =
      std::make_shared<hld_interfaces::srv::InitQBSoftHand::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::INIT_QBSOFTHAND, parameters)) {
    return;
  }

  if (parameters.size() != 0) {
    request->device_name = parameters[0];
    request->baud_rate = static_cast<uint32_t>(std::stoul(parameters[1]));
  }

  auto future = init_qbsofthand_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();

    if (response->success) {
      info_output(log_level::INFO, Event::INIT_QBSOFTHAND, response->message);
    } else {
      info_output(log_level::ERROR, Event::INIT_QBSOFTHAND, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::INIT_QBSOFTHAND,
                "Failed to call initialization service. ");
  }
}

void HLDClient::handle_set_closure_command() {
  auto request = std::make_shared<hld_interfaces::srv::SetClosure::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::SET_CLOSURE, parameters)) {
    return;
  }

  request->closure = std::stod(parameters[0]);
  request->current = std::stod(parameters[1]);
  request->velocity = std::stod(parameters[2]);

  auto future = set_closure_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      info_output(log_level::INFO, Event::SET_CLOSURE, response->message);
    } else {
      info_output(log_level::ERROR, Event::SET_CLOSURE, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::SET_CLOSURE,
                "Failed to call set closure service. ");
  }
}

void HLDClient::handle_set_queue_command() {
  auto request = std::make_shared<hld_interfaces::srv::SetQueue::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::SET_QUEUE, parameters)) {
    return;
  }

  request->queueing = parameters[0] == "true";

  auto future = set_queue_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      info_output(log_level::INFO, Event::SET_QUEUE, response->message);
    } else {
      info_output(log_level::ERROR, Event::SET_QUEUE, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::SET_QUEUE,
                "Failed to call set queue service. ");
  }
}

void HLDClient::handle_is_initialized_command() {
  auto request =
      std::make_shared<hld_interfaces::srv::IsInitialized::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::IS_INITIALIZED, parameters)) {
    return;
  }

  auto future = is_initialized_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      std::string message =
          "Initialization status retrieved successfully. \n QBSoftHand is " +
          std::string(response->is_initialized ? "" : "not") + " initialized";
      info_output(log_level::INFO, Event::IS_INITIALIZED, message);
    } else {
      info_output(log_level::ERROR, Event::IS_INITIALIZED, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::IS_INITIALIZED,
                "Failed to call is initialized service. ");
  }
}

void HLDClient::handle_get_position_command() {
  auto request = std::make_shared<hld_interfaces::srv::GetPosition::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::GET_POSITION, parameters)) {
    return;
  }

  auto future = get_position_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      std::string message = "Position retrieved successfully. \n Position: " +
                            std::to_string(response->position);
      info_output(log_level::INFO, Event::GET_POSITION, message);
    } else {
      info_output(log_level::ERROR, Event::GET_POSITION, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::GET_POSITION,
                "Failed to call get position service. ");
  }
}

void HLDClient::handle_get_current_command() {
  auto request = std::make_shared<hld_interfaces::srv::GetCurrent::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::GET_CURRENT, parameters)) {
    return;
  }

  auto future = get_current_client->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      std::string message = "Current retrieved successfully. \n Current: " +
                            std::to_string(response->current);
      info_output(log_level::INFO, Event::GET_CURRENT, message);
    } else {
      info_output(log_level::ERROR, Event::GET_CURRENT, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::GET_CURRENT,
                "Failed to call get current service. ");
  }
}

void HLDClient::handle_get_velocity_command() {
  auto request = std::make_shared<hld_interfaces::srv::GetVelocity::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::GET_VELOCITY, parameters)) {
    return;
  }

  auto future = get_velocity_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      std::string message = "Velocity retrieved successfully. \n Velocity: " +
                            std::to_string(response->velocity);
      info_output(log_level::INFO, Event::GET_VELOCITY, message);
    } else {
      info_output(log_level::ERROR, Event::GET_VELOCITY, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::GET_VELOCITY,
                "Failed to call get velocity service. ");
  }
}

void HLDClient::handle_emergency_stop_command() {
  auto request =
      std::make_shared<hld_interfaces::srv::EmergencyStop::Request>();

  std::vector<std::string> parameters = retrieve_parameters();
  if (!validate_parameters(Event::STOP, parameters)) {
    return;
  }

  auto future = emergency_stop_client_->async_send_request(request);

  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(),
                                         future) ==
      rclcpp::FutureReturnCode::SUCCESS) {
    auto response = future.get();
    if (response->success) {
      info_output(log_level::INFO, Event::STOP, response->message);
    } else {
      info_output(log_level::ERROR, Event::STOP, response->message);
    }
  } else {
    info_output(log_level::ERROR, Event::STOP, "Failed to call stop service. ");
  }
}

void HLDClient::info_output(const log_level& level, const Event& event,
                            const std::string& message) {
  std::cout << "" << std::endl;
  std::string formatted_message = "\n \n";
  formatted_message +=
      "Received command: " + state_machine_.event_to_string(event) + "\n" +
      "Info: " + state_machine_.get_event_info(event) + " \n-----\n" + message +
      "\n";

  switch (level) {
    case log_level::INFO:
      RCLCPP_INFO(this->get_logger(), "%s", formatted_message.c_str());
      break;
    case log_level::ERROR:
      RCLCPP_ERROR(this->get_logger(), "%s", formatted_message.c_str());
      break;
    case log_level::DEBUG:
      RCLCPP_DEBUG(this->get_logger(), "%s", formatted_message.c_str());
      break;
    default:
      RCLCPP_INFO(this->get_logger(), "%s", formatted_message.c_str());
      break;
  }
}

std::vector<std::string> HLDClient::retrieve_parameters() {
  std::vector<std::string> parameters;
  std::istringstream iss(input_);
  std::string param;

  // Skip the command part
  iss >> param;

  // Extract parameters
  while (iss >> param) {
    parameters.push_back(param);
  }

  return parameters;
}

bool HLDClient::validate_parameters(
    const Event& event, const std::vector<std::string>& parameters) {
  const auto expected_count =
      state_machine_.get_expected_parameter_count(event);

  // Validate parameter count.
  if (std::find(expected_count.begin(), expected_count.end(),
                parameters.size()) == expected_count.end()) {
    const std::string error_message =
        "Invalid number of parameters for command " +
        state_machine_.event_to_string(event) +
        ". Expected: " + std::to_string(expected_count.at(0)) +
        ", Received: " + std::to_string(parameters.size());

    info_output(log_level::ERROR, event, error_message);
    return false;
  }

  for (std::size_t index = 0; index < parameters.size(); ++index) {
    bool valid = true;

    if (event == Event::SET_CLOSURE) {
      try {
        std::size_t parsed_characters = 0;
        const double parsed_value =
            std::stod(parameters[index], &parsed_characters);

        valid = parsed_characters == parameters[index].size() &&
                std::isfinite(parsed_value);
      } catch (const std::exception&) {
        valid = false;
      }
    }

    if (event == Event::INIT_QBSOFTHAND && index == 1) {
      try {
        std::size_t parsed_characters = 0;
        const unsigned long parsed_value =
          std::stoul(parameters[index], &parsed_characters);

        valid = parsed_characters == parameters[index].size() &&
            parameters[index].find_first_not_of("0123456789") ==
              std::string::npos;
      } catch (const std::exception&) {
        valid = false;
      }
    }

    if (!valid) {
      const std::string error_message =
          "Invalid parameter type for command " +
          state_machine_.event_to_string(event) +
          ". Expected a numeric value, but received: " + parameters[index];

      info_output(log_level::ERROR, event, error_message);
      return false;
    }
  }

  return true;
}
