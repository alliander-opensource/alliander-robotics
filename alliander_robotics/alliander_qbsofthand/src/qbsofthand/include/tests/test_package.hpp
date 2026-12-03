// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <memory>
#include <rclcpp/rclcpp.hpp>

#include "hld_interfaces/hld_interfaces.hpp"

/**
 * @brief Test client node for calling qb SoftHand HLD services.
 *
 * This node creates typed ROS 2 service clients and exposes them to integration
 * tests that exercise the corresponding HLD server operations.
 */
class PackageTester : public rclcpp::Node {
 public:
  /**
   * @brief Construct the test node and create all HLD service clients.
   */
  PackageTester() : Node("server_tester") {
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

  /**
   * @brief Wait for the initialization service to become available.
   * @param timeout Maximum duration to wait for the service.
   * @return bool True if the service is available within the timeout.
   */
  bool waitForServices(std::chrono::seconds timeout) {
    return init_qbsofthand_client_->wait_for_service(timeout);
  }

  /**
   * @brief Send an initialize-qbSoftHand request.
   * @param request Service request describing the requested initialization.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::FutureAndRequestId
  send_init_request(
      std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request> request) {
    std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request> request)
    {
        return init_qbsofthand_client_->async_send_request(request);
    }

  /**
   * @brief Send a closure-command request.
   * @param request Service request containing the closure parameters.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::SetClosure>::FutureAndRequestId
  send_set_closure_request(
      std::shared_ptr<hld_interfaces::srv::SetClosure::Request> request) {
    std::shared_ptr<hld_interfaces::srv::SetClosure::Request> request)
    {
        return set_closure_client_->async_send_request(request);
    }

  /**
   * @brief Send a queue-mode request.
   * @param request Service request containing the requested queue mode.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::SetQueue>::FutureAndRequestId
  send_set_queue_request(
      std::shared_ptr<hld_interfaces::srv::SetQueue::Request> request) {
    std::shared_ptr<hld_interfaces::srv::SetQueue::Request> request)
    {
        return set_queue_client_->async_send_request(request);
    }

  /**
   * @brief Query whether the qb SoftHand is initialized.
   * @param request Service request for the initialization-status query.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::IsInitialized>::FutureAndRequestId
  send_is_initialized_request(
      std::shared_ptr<hld_interfaces::srv::IsInitialized::Request> request) {
    std::shared_ptr<hld_interfaces::srv::IsInitialized::Request> request)
    {
        return is_initialized_client_->async_send_request(request);
    }

  /**
   * @brief Query the current hand position.
   * @param request Service request for the position query.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::GetPosition>::FutureAndRequestId
  send_get_position_request(
      std::shared_ptr<hld_interfaces::srv::GetPosition::Request> request) {
    std::shared_ptr<hld_interfaces::srv::GetPosition::Request> request)
    {
        return get_position_client_->async_send_request(request);
    }

  /**
   * @brief Query the current motor current.
   * @param request Service request for the current query.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::GetCurrent>::FutureAndRequestId
  send_get_current_request(
      std::shared_ptr<hld_interfaces::srv::GetCurrent::Request> request) {
    std::shared_ptr<hld_interfaces::srv::GetCurrent::Request> request)
    {
        return get_current_client_->async_send_request(request);
    }

  /**
   * @brief Query the current hand velocity.
   * @param request Service request for the velocity query.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::GetVelocity>::FutureAndRequestId
  send_get_velocity_request(
      std::shared_ptr<hld_interfaces::srv::GetVelocity::Request> request) {
    std::shared_ptr<hld_interfaces::srv::GetVelocity::Request> request)
    {
        return get_velocity_client_->async_send_request(request);
    }

  /**
   * @brief Send an emergency-stop request.
   * @param request Empty or configured emergency-stop service request.
   * @return Future and request identifier for the asynchronous call.
   */
  rclcpp::Client<hld_interfaces::srv::EmergencyStop>::FutureAndRequestId
  send_emergency_stop_request(
      std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request> request) {
    std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request> request)
    {
        return emergency_stop_client_->async_send_request(request);
    }

 private:
  /** @brief Client for initializing the qb SoftHand. */
  rclcpp::Client<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
      init_qbsofthand_client_;
  /** @brief Client for sending closure commands. */
  rclcpp::Client<hld_interfaces::srv::SetClosure>::SharedPtr
      set_closure_client_;
  /** @brief Client for enabling or disabling command queueing. */
  rclcpp::Client<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_client_;
  /** @brief Client for querying initialization status. */
  rclcpp::Client<hld_interfaces::srv::IsInitialized>::SharedPtr
      is_initialized_client_;
  /** @brief Client for querying motor position. */
  rclcpp::Client<hld_interfaces::srv::GetPosition>::SharedPtr
      get_position_client_;
  /** @brief Client for querying motor current. */
  rclcpp::Client<hld_interfaces::srv::GetCurrent>::SharedPtr
      get_current_client_;
  /** @brief Client for querying motor velocity. */
  rclcpp::Client<hld_interfaces::srv::GetVelocity>::SharedPtr
      get_velocity_client_;
  /** @brief Client for sending emergency-stop commands. */
  rclcpp::Client<hld_interfaces::srv::EmergencyStop>::SharedPtr
      emergency_stop_client_;
};
