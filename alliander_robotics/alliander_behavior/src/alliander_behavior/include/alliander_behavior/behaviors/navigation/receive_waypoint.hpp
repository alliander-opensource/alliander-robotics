// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
#pragma once

#include <behaviortree_ros2/bt_topic_sub_node.hpp>
#include <cstddef>
#include <string>

#include "geometry_msgs/msg/pose_stamped.hpp"

namespace alliander_behavior {

/// Class that handles incoming waypoints.
class ReceiveWaypoint
    : public BT::RosTopicSubNode<geometry_msgs::msg::PoseStamped> {
 public:
  /**
   * @brief initializes the ReceiveWaypoint object.
   * @param name BT node name.
   * @param conf BT node config with port mappings, runtime config, etc.
   * @param params ROS2 context for BT.ROS2.
   */
  ReceiveWaypoint(const std::string& name, const BT::NodeConfig& conf,
                  const BT::RosNodeParams& params)
      : BT::RosTopicSubNode<geometry_msgs::msg::PoseStamped>(name, conf,
                                                             params) {}

  /**
   * @brief fills out the BT.CPP input/output ports.
   * @return BT.CPP ports list.
   */
  static BT::PortsList providedPorts() {
    return providedBasicPorts(
        {BT::OutputPort<geometry_msgs::msg::PoseStamped>("pose")});
  }

  /**
   * @brief overrides standard onTick() behavior. Checks whether the route is
   * admissable and sets some blackboard state.
   * @param msg incoming GPS waypoints.
   * @return status for this BT node.
   */
  BT::NodeStatus onTick(
      const std::shared_ptr<geometry_msgs::msg::PoseStamped>& msg) override {
    if (!msg) return BT::NodeStatus::FAILURE;
    RCLCPP_INFO(logger(), "%s: received goal pose", name().c_str());
    setOutput("pose", *msg);
    return BT::NodeStatus::SUCCESS;
  }
};

}  // namespace alliander_behavior
