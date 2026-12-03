// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef HLD_CLIENT__HLD_CLIENT_HPP_
#define HLD_CLIENT__HLD_CLIENT_HPP_

#include <vector>

#include "HandStateMachine.hpp"
#include "hld_interfaces/hld_interfaces.hpp"
#include "rclcpp/rclcpp.hpp"

enum class log_level { INFO, ERROR, DEBUG };

class HLDClient : public rclcpp::Node
{
public:
    HLDClient();

    ~HLDClient();

    /**
   * @brief Runs while client is available for input commands, handles all the
   * inputs
   *
   */
    void run();

private:
    /**
   * @brief handles 'init' command
   *
   * @param input serial input
   */
    void handle_init_qbsofthand_command();

    /**
   * @brief handles 'set closure' command
   *
   * @param input serial input
   */
    void handle_set_closure_command();

    /**
   * @brief handles 'set queue' command
   *
   */
    void handle_set_queue_command();

    /**
   * @brief handles 'is initialized' command
   *
   */
    void handle_is_initialized_command();

    /**
   * @brief handles 'position' command
   *
   */
    void handle_get_position_command();

    /**
   * @brief handles 'current' command
   *
   */
    void handle_get_current_command();

    /**
   * @brief handles 'velocity' command
   *
   */
    void handle_get_velocity_command();

    /**
   * @brief handles 'stop' command
   *
   */
    void handle_emergency_stop_command();

    /**
   * @brief posts an info message to the console with standard formatting
   *
   * @param command the command for which to output info
   * @param message the message to output
   */
    void info_output(const log_level& level, const Event& event,
                     const std::string& message);

    /**
   * @brief retrieves the parameters from the input string
   *
   * @param input the input string
   * @return std::vector<std::string> vector with all parameters
   */
    std::vector<std::string> retrieve_parameters();

    /**
   * @brief Validates the parameters for a given command.
   *
   * @param command The command to validate parameters for.
   * @param parameters The parameters to validate.
   * @return true if the parameters are valid, false otherwise.
   */
    bool validate_parameters(const Event& event,
                             const std::vector<std::string>& parameters);

    rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
    init_qbsofthand_client_;

    rclcpp::Client<hld_interfaces::srv::SetClosure>::SharedPtr
    set_closure_client_;

    rclcpp::Client<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_client_;

    rclcpp::Client<hld_interfaces::srv::IsInitialized>::SharedPtr
    is_initialized_client_;

    rclcpp::Client<hld_interfaces::srv::GetPosition>::SharedPtr
    get_position_client_;

    rclcpp::Client<hld_interfaces::srv::GetCurrent>::SharedPtr get_current_client;

    rclcpp::Client<hld_interfaces::srv::GetVelocity>::SharedPtr
    get_velocity_client_;

    rclcpp::Client<hld_interfaces::srv::EmergencyStop>::SharedPtr
    emergency_stop_client_;

    std::string input_;
    HandStateMachine state_machine_;
};

#endif // HLD_CLIENT__HLD_CLIENT_HPP_
