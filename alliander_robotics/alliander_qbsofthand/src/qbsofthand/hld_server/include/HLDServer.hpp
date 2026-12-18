// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef HLD_SERVER__HLD_SERVER_HPP_
#define HLD_SERVER__HLD_SERVER_HPP_

#include <memory>
#include <string>

#include "HandStateMachine.hpp"
#include "hld_interfaces/hld_interfaces.hpp"
#include "interfaces/IQBSoftHandIndustry.hpp"
#include "lld/LLDQBSoftHandSerial.hpp"
#include "lld/LLDQBSoftHandSimulation.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

/**
 * @brief ROS 2 high-level server that exposes qb SoftHand control services.
 *
 * The server owns the active low-level industry implementation, tracks hand
 * state, validates state-transition events, and dispatches service requests to
 * the serial or simulation backend.
 */
class HLDServer : public rclcpp::Node {
 public:
  /**
   * @brief Constructs a new HLDServer object and initializes the ROS2 node.
   *
   * This constructor initializes the ROS2 node with the name "hld_server" and
   * sets up the necessary services for handling hand control commands.
   * @param lld_node Optional parent node used to construct the simulation
   * @param init_soft_hand Flag indicating whether to initialize the qb SoftHand
   * by default or not. If false, the qb SoftHand will be initialized during
   * server startup; if true, the qbsofthand will be initialized via the
   * service.
   */
  explicit HLDServer(rclcpp::Node::SharedPtr lld_node = nullptr,
                     bool init_soft_hand = true);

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
   * @param request Initialization request containing a device name and baud
   * rate.
   * @param response Response indicating initialization success and status.
   */
  void init_qbsofthand_callback(
      const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Request>&
          request,
      const std::shared_ptr<hld_interfaces::srv::InitQBSoftHand::Response>&
          response);

  /**
   * @brief Checks if the qbSoftHand is currently holding an object based on
   * 'isHolding'
   * @param response shared pointer to the response.
   */
  void is_holding_callback(
      const std::shared_ptr<hld_interfaces::srv::IsHolding::Request>&,
      const std::shared_ptr<hld_interfaces::srv::IsHolding::Response>& response)
      const;

  /**
   * @brief Set the closure parameter of the qbSoftHand based on 'setClosure'
   * command from client.
   *
   * @param request Closure request containing position, velocity, and current.
   * @param response Response indicating whether the closure command succeeded.
   */
  void set_closure_callback(
      const std::shared_ptr<hld_interfaces::srv::SetClosure::Request>& request,
      const std::shared_ptr<hld_interfaces::srv::SetClosure::Response>&
          response);

  /**
   * @brief Set the queue parameter of the qbSoftHand based on 'setQueue'
   * command from client.
   *
   * @param request Queue request containing the requested queueing mode.
   * @param response Response indicating whether queueing was configured.
   */
  void set_queue_callback(
      const std::shared_ptr<hld_interfaces::srv::SetQueue::Request>& request,
      const std::shared_ptr<hld_interfaces::srv::SetQueue::Response>& response)
      const;

  /**
   * @brief Get the initialization status of the qbSoftHand based on
   * 'isInitialized' command from client.
   *
   * @param request Initialization-status request.
   * @param response Response containing the initialization status and message.
   */
  void is_initialized_callback(
      const std::shared_ptr<hld_interfaces::srv::IsInitialized::Request>&
          request,
      const std::shared_ptr<hld_interfaces::srv::IsInitialized::Response>&
          response) const;

  /**
   * @brief Get the position paramter of the qbSoftHand based on 'getPosition'
   * command from client.
   *
   * @param request Position query request.
   * @param response Response containing the hand position and status.
   */
  void get_position_callback(
      const std::shared_ptr<hld_interfaces::srv::GetPosition::Request>& request,
      const std::shared_ptr<hld_interfaces::srv::GetPosition::Response>&
          response) const;

  /**
   * @brief Get the current parameter of the qbSoftHand based on 'getCurrent'
   * command from client.
   *
   * @param request Current query request.
   * @param response Response containing the motor current and status.
   */
  void get_current_callback(
      const std::shared_ptr<hld_interfaces::srv::GetCurrent::Request>& request,
      const std::shared_ptr<hld_interfaces::srv::GetCurrent::Response>&
          response) const;

  /**
   * @brief Get the velocity parameter of the qbSoftHand based on 'getVelocity'
   * command from client.
   *
   * @param request Velocity query request.
   * @param response Response containing the motor velocity and status.
   */
  void get_velocity_callback(
      const std::shared_ptr<hld_interfaces::srv::GetVelocity::Request>& request,
      const std::shared_ptr<hld_interfaces::srv::GetVelocity::Response>&
          response) const;

  /**
   * @brief Emergency stop the qbSoftHand based on 'emergencyStop' command from
   * client.
   *
   * @param request Emergency-stop request.
   * @param response Response indicating whether the stop operation succeeded.
   */
  void emergency_stop_callback(
      const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Request>&
          request,
      const std::shared_ptr<hld_interfaces::srv::EmergencyStop::Response>&
          response);

  /** @brief Publish measured hand position for the robot state publisher. */
  void publish_joint_state();

 private:
  /** @brief ROS 2 service for initializing the qb SoftHand. */
  rclcpp::Service<hld_interfaces::srv::InitQBSoftHand>::SharedPtr
      init_qbsofthand_srv_;
  /** @brief ROS 2 service for setting closure position. */
  rclcpp::Service<hld_interfaces::srv::SetClosure>::SharedPtr set_closure_srv_;
  /** @brief ROS 2 service for setting stable-grasp queueing mode. */
  rclcpp::Service<hld_interfaces::srv::SetQueue>::SharedPtr set_queue_srv_;
  /** @brief ROS 2 service for querying initialization status. */
  rclcpp::Service<hld_interfaces::srv::IsInitialized>::SharedPtr
      is_initialized_srv_;
  /** @brief ROS 2 service for querying hand position. */
  rclcpp::Service<hld_interfaces::srv::GetPosition>::SharedPtr
      get_position_srv_;
  /** @brief ROS 2 service for querying motor current. */
  rclcpp::Service<hld_interfaces::srv::GetCurrent>::SharedPtr get_current_srv_;
  /** @brief ROS 2 service for querying motor velocity. */
  rclcpp::Service<hld_interfaces::srv::GetVelocity>::SharedPtr
      get_velocity_srv_;
  /** @brief ROS 2 service for requesting an emergency stop. */
  rclcpp::Service<hld_interfaces::srv::EmergencyStop>::SharedPtr
      emergency_stop_srv_;
  /** @brief ROS 2 service for estimating whether an object is held. */
  rclcpp::Service<hld_interfaces::srv::IsHolding>::SharedPtr is_holding_srv_;
  /** @brief ROS 2 publisher for the measured hand joint state. */
  rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr
      joint_state_publisher_;
  /** @brief Timer for periodically publishing the measured hand joint state. */
  rclcpp::TimerBase::SharedPtr joint_state_timer_;
  /** @brief Lower limit of the hand joint position range. */
  double joint_position_lower_;
  /** @brief Upper limit of the hand joint position range. */
  double joint_position_upper_;

  /** @brief Optional parent node used by the simulation low-level backend. */
  rclcpp::Node::SharedPtr lld_node_;
  /** @brief Active serial or simulation low-level hand implementation. */
  std::unique_ptr<IQBSoftHandIndustry> qbsoft_hand_;
  /** @brief State machine tracking valid server events and hand state. */
  HandStateMachine state_machine_;
};

#endif  // HLD_SERVER__HLD_SERVER_HPP_
