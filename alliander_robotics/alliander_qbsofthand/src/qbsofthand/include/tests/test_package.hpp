// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <memory>
#include <rclcpp/rclcpp.hpp>

#include "hld_interfaces/hld_interfaces.hpp"

/**
 * Client node used by the tests. It calls the services of the HLDServer.
 */
class PackageTester : public rclcpp::Node
{
public:
    PackageTester() : Node("server_tester")
    {
        init_qbsofthand_client_ =
            this->create_client<hld_interfaces::srv::InitQBSoftHand>(
                "init_qbsofthand");
        set_closure_client_ =
            this->create_client<hld_interfaces::srv::SetClosure>("set_closure");
        set_queue_client_ =
            this->create_client<hld_interfaces::srv::SetQueue>("set_queue");
        is_initialized_client_ =
            this->create_client<hld_interfaces::srv::IsInitialized>(
                "is_initialized");
        get_position_client_ =
            this->create_client<hld_interfaces::srv::GetPosition>("get_position");
        get_current_client_ =
            this->create_client<hld_interfaces::srv::GetCurrent>("get_current");
        get_velocity_client_ =
            this->create_client<hld_interfaces::srv::GetVelocity>("get_velocity");
        emergency_stop_client_ =
            this->create_client<hld_interfaces::srv::EmergencyStop>(
                "emergency_stop");
    }

    bool waitForServices(std::chrono::seconds timeout)
    {
        return init_qbsofthand_client_->wait_for_service(timeout);
    }

    rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::FutureAndRequestId
    send_init_request(
        std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request> request)
    {
        return init_qbsofthand_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::SetClosure>::FutureAndRequestId
    send_set_closure_request(
        std::shared_ptr<hld_interfaces::srv::SetClosure::Request> request)
    {
        return set_closure_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::SetQueue>::FutureAndRequestId
    send_set_queue_request(
        std::shared_ptr<hld_interfaces::srv::SetQueue::Request> request)
    {
        return set_queue_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::IsInitialized>::FutureAndRequestId
    send_is_initialized_request(
        std::shared_ptr<hld_interfaces::srv::IsInitialized::Request> request)
    {
        return is_initialized_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::GetPosition>::FutureAndRequestId
    send_get_position_request(
        std::shared_ptr<hld_interfaces::srv::GetPosition::Request> request)
    {
        return get_position_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::GetCurrent>::FutureAndRequestId
    send_get_current_request(
        std::shared_ptr<hld_interfaces::srv::GetCurrent::Request> request)
    {
        return get_current_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::GetVelocity>::FutureAndRequestId
    send_get_velocity_request(
        std::shared_ptr<hld_interfaces::srv::GetVelocity::Request> request)
    {
        return get_velocity_client_->async_send_request(request);
    }

    rclcpp::Client<hld_interfaces::srv::EmergencyStop>::FutureAndRequestId
    send_emergency_stop_request(
        std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request> request)
    {
        return emergency_stop_client_->async_send_request(request);
    }

private:
    rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
    init_qbsofthand_client_;
    rclcpp::Client<hld_interfaces::srv::SetClosure>::SharedPtr
    set_closure_client_;
    rclcpp::Client<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_client_;
    rclcpp::Client<hld_interfaces::srv::IsInitialized>::SharedPtr
    is_initialized_client_;
    rclcpp::Client<hld_interfaces::srv::GetPosition>::SharedPtr
    get_position_client_;
    rclcpp::Client<hld_interfaces::srv::GetCurrent>::SharedPtr
    get_current_client_;
    rclcpp::Client<hld_interfaces::srv::GetVelocity>::SharedPtr
    get_velocity_client_;
    rclcpp::Client<hld_interfaces::srv::EmergencyStop>::SharedPtr
    emergency_stop_client_;
};
