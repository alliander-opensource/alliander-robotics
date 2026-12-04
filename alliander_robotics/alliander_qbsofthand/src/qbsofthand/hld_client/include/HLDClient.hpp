// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef HLD_CLIENT__HLD_CLIENT_HPP_
#define HLD_CLIENT__HLD_CLIENT_HPP_

#include <vector>

#include "HandStateMachine.hpp"
#include "hld_interfaces/hld_interfaces.hpp"
#include "rclcpp/rclcpp.hpp"

/**
 * @brief Identifies the severity and formatting level for console output.
 */
enum class log_level {
  INFO,  /**< Informational client message. */
  ERROR, /**< Error or failed-operation message. */
  DEBUG  /**< Debug-level diagnostic message. */
};

/**
 * @brief Interactive ROS 2 command-line client for the qb SoftHand HLD server.
 *
 * Reads commands from standard input, validates their parameters, calls the
 * corresponding HLD services, and prints formatted responses to the console.
 */
class HLDClient : public rclcpp::Node {
 public:
  /**
   * @brief Construct the HLD client and create all HLD service clients.
   */
  HLDClient();

  /**
   * @brief Destroy the HLD client node.
   */
  ~HLDClient();

  /**
   * @brief Run the interactive command loop until exit or ROS 2 shutdown.
   *
   * Reads commands from standard input, parses them, dispatches the
   * corresponding command handler, and prints command results.
   */
  void run();

 private:
  /**
   * @brief Handle the `init` command and initialize the qb SoftHand.
   *
   * Accepts either no parameters, using defaults, or a device name and baud
   * rate. The parameters are read from the current input line.
   */
  void handle_init_qbsofthand_command();

  /**
   * @brief Handle the `set` command and send a closure reference.
   *
   * The closure position, current, and velocity parameters are read from the
   * current input line.
   */
  void handle_set_closure_command();

  /**
   * @brief Handle the `queue` command and set queueing mode.
   */
  void handle_set_queue_command();

  /**
   * @brief Handle the `state` command and query initialization status.
   */
  void handle_is_initialized_command();

  /**
   * @brief Handle the `position` command and query motor position.
   */
  void handle_get_position_command();

  /**
   * @brief Handle the `current` command and query motor current.
   */
  void handle_get_current_command();

  /**
   * @brief Handle the `velocity` command and query motor velocity.
   */
  void handle_get_velocity_command();

  /**
   * @brief Handle the `stop` command and request an emergency stop.
   */
  void handle_emergency_stop_command();

  /**
   * @brief Print a consistently formatted client message.
   *
   * @param level Severity and ROS 2 logger used for the message.
   * @param event Event associated with the command output.
   * @param message Response or diagnostic text to print.
   */
  void info_output(const log_level& level, const Event& event,
                   const std::string& message);

  /**
   * @brief Retrieve parameters from the currently stored input line.
   *
   * @return std::vector<std::string> Parameters following the command word.
   */
  std::vector<std::string> retrieve_parameters();

  /**
   * @brief Validate parameters for a command event.
   *
   * @param event Command event whose parameter rules are used.
   * @param parameters Parameters read from the input line.
   * @return true If the parameter count and supported types are valid; false
   * otherwise.
   */
  bool validate_parameters(const Event& event,
                           const std::vector<std::string>& parameters);

  /** @brief ROS 2 client for the init-qbSoftHand service. */
  rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
      init_qbsofthand_client_;

  /** @brief ROS 2 client for the set-closure service. */
  rclcpp::Client<hld_interfaces::srv::SetClosure>::SharedPtr
      set_closure_client_;

  /** @brief ROS 2 client for the set-queue service. */
  rclcpp::Client<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_client_;

  /** @brief ROS 2 client for the is-initialized service. */
  rclcpp::Client<hld_interfaces::srv::IsInitialized>::SharedPtr
      is_initialized_client_;

  /** @brief ROS 2 client for the get-position service. */
  rclcpp::Client<hld_interfaces::srv::GetPosition>::SharedPtr
      get_position_client_;

  /** @brief ROS 2 client for the get-current service. */
  rclcpp::Client<hld_interfaces::srv::GetCurrent>::SharedPtr get_current_client;

  /** @brief ROS 2 client for the get-velocity service. */
  rclcpp::Client<hld_interfaces::srv::GetVelocity>::SharedPtr
      get_velocity_client_;

  /** @brief ROS 2 client for the emergency-stop service. */
  rclcpp::Client<hld_interfaces::srv::EmergencyStop>::SharedPtr
      emergency_stop_client_;

  /** @brief Most recently read interactive command line. */
  std::string input_;
  /** @brief State-machine data used to parse and describe client commands. */
  HandStateMachine state_machine_;
};

#endif  // HLD_CLIENT__HLD_CLIENT_HPP_
