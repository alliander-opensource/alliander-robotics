// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef HLD_SERVER__HLD_SERVER_HPP_
#define HLD_SERVER__HLD_SERVER_HPP_

#include <memory>

#include "HandStateMachine.hpp"
#include "hld_interfaces/hld_interfaces.hpp"
#include "interfaces/IQBSoftHandIndustry.hpp"
#include "lld/LLDQBSoftHandSerial.hpp"
#include "lld/LLDQBSoftHandSimulation.hpp"
#include "rclcpp/rclcpp.hpp"

class HLDServer : public rclcpp::Node
{
public:
    /**
   * @brief Constructs a new HLDServer object and initializes the ROS2 node.
   *
   * This constructor initializes the ROS2 node with the name "hld_server" and
   * sets up the necessary services for handling hand control commands.
   */
    explicit HLDServer(rclcpp::Node::SharedPtr lld_node = nullptr);

    /**
   * @brief Destroys the HLDServer object and cleans up resources.
   *
   * This destructor is responsible for cleaning up any resources used by the
   * HLDServer, including shutting down the ROS2 node and releasing any
   * allocated memory.
   */
    ~HLDServer() override = default;

    /**
   * @brief Deleted copy constructor to prevent copying of HLDServer instances.
   *
   * This copy constructor is deleted to ensure that HLDServer instances cannot
   * be copied, as copying may lead to resource management issues and
   * unexpected behavior.
   *
   * @param other The HLDServer instance to copy (not used).
   */
    HLDServer(const HLDServer&) = delete;

    /**
   * @brief Deleted assignment operator to prevent assignment of HLDServer
   * instances.
   */
    HLDServer& operator=(const HLDServer&) = delete;

    /**
   * @brief Initializes qbSoftHand based on 'init' command from client.
   *
   * @param request Shared pointer to the initialization request.
   * @param response Shared pointer to the response.
   */
    void init_qbsofthand_callback(
        const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request>
        & request,
        const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Response>
        & response);

    /**
   * @brief Set the closure parameter of the qbSoftHand based on 'setClosure'
   * command from client.
   *
   * @param request Shared pointer to the set closure request.
   * @param response Shared pointer to the response.
   */
    void set_closure_callback(
        const std::shared_ptr<hld_interfaces::srv::SetClosure::Request>& request,
        const std::shared_ptr<hld_interfaces::srv::SetClosure::Response>
        & response);

    /**
   * @brief Set the queue parameter of the qbSoftHand based on 'setQueue'
   * command from client.
   *
   * @param request Shared pointer to the set queue request.
   * @param response Shared pointer to the response.
   */
    void set_queue_callback(
        const std::shared_ptr<hld_interfaces::srv::SetQueue::Request>& request,
        const std::shared_ptr<hld_interfaces::srv::SetQueue::Response>& response)
    const;

    /**
   * @brief Get the initialization status of the qbSoftHand based on
   * 'isInitialized' command from client.
   *
   * @param request Shared pointer to the is initialized request.
   * @param response Shared pointer to the response.
   */
    void is_initialized_callback(
        const std::shared_ptr<hld_interfaces::srv::IsInitialized::Request>
        & request,
        const std::shared_ptr<hld_interfaces::srv::IsInitialized::Response>
        & response) const;

    /**
   * @brief Get the position paramter of the qbSoftHand based on 'getPosition'
   * command from client.
   *
   * @param request Shared pointer to the get position request.
   * @param response Shared pointer to the response.
   */
    void get_position_callback(
        const std::shared_ptr<hld_interfaces::srv::GetPosition::Request>& request,
        const std::shared_ptr<hld_interfaces::srv::GetPosition::Response>
        & response) const;

    /**
   * @brief Get the current parameter of the qbSoftHand based on 'getCurrent'
   * command from client.
   *
   * @param request Shared pointer to the get current request.
   * @param response Shared pointer to the response.
   */
    void get_current_callback(
        const std::shared_ptr<hld_interfaces::srv::GetCurrent::Request>& request,
        const std::shared_ptr<hld_interfaces::srv::GetCurrent::Response>
        & response) const;

    /**
   * @brief Get the velocity parameter of the qbSoftHand based on 'getVelocity'
   * command from client.
   *
   * @param request Shared pointer to the get velocity request.
   * @param response Shared pointer to the response.
   */
    void get_velocity_callback(
        const std::shared_ptr<hld_interfaces::srv::GetVelocity::Request>& request,
        const std::shared_ptr<hld_interfaces::srv::GetVelocity::Response>
        & response) const;

    /**
   * @brief Emergency stop the qbSoftHand based on 'emergencyStop' command from
   * client.
   *
   * @param request Shared pointer to the emergency stop request
   * @param response Shared pointer to the response.
   */
    void emergency_stop_callback(
        const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request>
        & request,
        const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Response>
        & response);

    /**
   * @brief Checks if the qbSoftHand is currently holding an object based on
   * 'isHolding'
   * @param response shared pointer to the response.
   */
    void is_holding_callback(
        const std::shared_ptr<hld_interfaces::srv::IsHolding::Request>&,
        const std::shared_ptr<hld_interfaces::srv::IsHolding::Response>& response)
    const;

private:
    rclcpp::Service<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
    init_qbsofthand_srv_;
    rclcpp::Service<hld_interfaces::srv::SetClosure>::SharedPtr set_closure_srv_;
    rclcpp::Service<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_srv_;
    rclcpp::Service<hld_interfaces::srv::IsInitialized>::SharedPtr
    is_initialized_srv_;
    rclcpp::Service<hld_interfaces::srv::GetPosition>::SharedPtr
    get_position_srv_;
    rclcpp::Service<hld_interfaces::srv::GetCurrent>::SharedPtr get_current_srv_;
    rclcpp::Service<hld_interfaces::srv::GetVelocity>::SharedPtr
    get_velocity_srv_;
    rclcpp::Service<hld_interfaces::srv::EmergencyStop>::SharedPtr
    emergency_stop_srv_;
    rclcpp::Service<hld_interfaces::srv::IsHolding>::SharedPtr is_holding_srv_;

    rclcpp::Node::SharedPtr lld_node_;
    std::unique_ptr<IQBSoftHandIndustry> qbsoft_hand_;
    HandStateMachine state_machine_;
};

#endif // HLD_SERVER__HLD_SERVER_HPP_
