// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
#pragma once

#include <behaviortree_ros2/bt_topic_sub_node.hpp>
#include <geographic_msgs/msg/geo_pose_stamped.hpp>
#include <geometry_msgs/msg/quaternion.hpp>
#include <string>

namespace alliander_behavior {

/// Class that handles incoming geopose.
class ReceiveGeoPose
    : public BT::RosTopicSubNode<geographic_msgs::msg::GeoPoseStamped> {
 public:
  /**
   * @brief initializes the ReceiveGeoPose object.
   * @param name BT node name.
   * @param conf BT node config with port mappings, runtime config, etc.
   * @param params ROS2 context for BT.ROS2.
   */
  ReceiveGeoPose(const std::string& name, const BT::NodeConfig& conf,
                 const BT::RosNodeParams& params)
      : BT::RosTopicSubNode<geographic_msgs::msg::GeoPoseStamped>(name, conf,
                                                                  params) {}

  /**
   * @brief fills out the BT.CPP input/output ports.
   * @return BT.CPP ports list.
   */
  static BT::PortsList providedPorts() {
    return providedBasicPorts(
        {BT::OutputPort<double>("latitude"),
         BT::OutputPort<double>("longitude"),
         BT::OutputPort<geometry_msgs::msg::Quaternion>("orientation")});
  }

  /**
   * @brief overrides standard onTick() behavior. Checks whether the geopose is
   * admissable and sets some blackboard state.
   * @param msg incoming geopose.
   * @return status for this BT node.
   */
  BT::NodeStatus onTick(
      const std::shared_ptr<geographic_msgs::msg::GeoPoseStamped>& msg)
      override {
    if (!msg) return BT::NodeStatus::FAILURE;
    setOutput("latitude", msg->pose.position.latitude);
    setOutput("longitude", msg->pose.position.longitude);
    setOutput("orientation", msg->pose.orientation);
    return BT::NodeStatus::SUCCESS;
  }
};

}  // namespace alliander_behavior
