// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
#pragma once

#include <behaviortree_cpp/basic_types.h>

#include <behaviortree_ros2/bt_topic_sub_node.hpp>
#include <chrono>
#include <cmath>
#include <diagnostic_msgs/diagnostic_msgs/msg/diagnostic_array.hpp>
#include <diagnostic_msgs/diagnostic_msgs/msg/diagnostic_status.hpp>
#include <map>
#include <rclcpp/duration.hpp>
#include <rclcpp/logging.hpp>
#include <sstream>
#include <string>
#include <vector>

/// Struct that keeps track of a diagnostic status and its latest timestamp.
/// This allows the BT to transition to a fault state if a diagnostics publisher
/// crashes.
struct Entry {
  /// The DiagnosticStatus (containing hardware ID, status, etc).
  diagnostic_msgs::msg::DiagnosticStatus status;
  /// Latest timestamp the message was PUBLISHED on the diagnostics topic.
  rclcpp::Time stamp;
};

namespace alliander_behavior {

/// Behavior that returns SUCCESS if any of the monitored diagnostics is ERROR
/// or STALE.
class HasDiagnosticsFault
    : public BT::RosTopicSubNode<diagnostic_msgs::msg::DiagnosticArray> {
 public:
  /**
   * @brief initializes an HasDiagnosticsFault object.
   * @param name BT node name.
   * @param conf BT config, including port mappings.
   * @param params ROS2 context.
   */
  HasDiagnosticsFault(const std::string& name, const BT::NodeConfig& conf,
                      const BT::RosNodeParams& params)
      : BT::RosTopicSubNode<diagnostic_msgs::msg::DiagnosticArray>(name, conf,
                                                                   params) {
    auto node = node_.lock();

    if (node) {
      constexpr auto PARAM_NAME = "diagnostics.monitored_names";

      if (!node->has_parameter(PARAM_NAME)) {
        node->declare_parameter<std::vector<std::string>>(
            PARAM_NAME, std::vector<std::string>{});
      }

      node->get_parameter(PARAM_NAME, diagnostics_);

      std::ostringstream oss;
      for (const auto& diag : diagnostics_) {
        oss << "\n - " << diag;

        // Initialize latest diagnostic msg as STALE
        diagnostic_msgs::msg::DiagnosticStatus stat;
        stat.name = diag;
        stat.level = diagnostic_msgs::msg::DiagnosticStatus::STALE;
        latest_diag_[diag] = {
            stat, rclcpp::Time(0, 0, node->get_clock()->get_clock_type())};
      }
      RCLCPP_INFO(logger(), "Monitoring the following diagnostics: %s",
                  oss.str().c_str());
    }
  }

  /**
   * @brief fills out BT.CPP ports list.
   * @return BT.CPP ports list.
   */
  static BT::PortsList providedPorts() {
    return providedBasicPorts({BT::InputPort<unsigned>(
        "stale_timeout_ms", "3000",
        "Diagnostics considered failing if no messages come in on /diagnostics "
        "for this long")});
  }

  /**
   * @brief Process an incoming diagnostic array.
   * @param msg Received diagnostic array.
   * @return NodeStatus after ticking.
   */
  BT::NodeStatus onTick(
      const std::shared_ptr<diagnostic_msgs::msg::DiagnosticArray>& msg)
      override {
    auto stale_timeout_ms = getInput<unsigned>("stale_timeout_ms");
    if (!stale_timeout_ms) {
      RCLCPP_ERROR(logger(), "HasDiagnosticsFault: bad port: %s",
                   stale_timeout_ms.error().c_str());
      return BT::NodeStatus::SUCCESS;
    }

    auto node = node_.lock();

    if (!node) return BT::NodeStatus::SUCCESS;

    const auto now = node->now();

    if (msg) {
      // Update diagnostics with latest stamp
      for (auto& s : msg->status) {
        if (auto it = latest_diag_.find(s.name); it != latest_diag_.end()) {
          it->second = {s, now};
        }
      }
    }

    // Check all latest messages
    std::vector<std::string> ok_diagnostics{};
    std::vector<std::string> warn_diagnostics{};
    std::vector<std::string> bad_diagnostics{};
    const rclcpp::Duration timeout{
        std::chrono::milliseconds(stale_timeout_ms.value())};

    for (auto& [name, e] : latest_diag_) {
      if (e.stamp.nanoseconds() == 0 || (now - e.stamp) > timeout) {
        e.status.level = diagnostic_msgs::msg::DiagnosticStatus::STALE;
        e.status.message = "no update received";
      }

      std::string level{"OK"};
      if (e.status.level == diagnostic_msgs::msg::DiagnosticStatus::ERROR) {
        level = "ERROR";
      } else if (e.status.level ==
                 diagnostic_msgs::msg::DiagnosticStatus::STALE) {
        level = "STALE";
      } else if (e.status.level ==
                 diagnostic_msgs::msg::DiagnosticStatus::WARN) {
        level = "WARN";
      }

      if (e.status.level == diagnostic_msgs::msg::DiagnosticStatus::ERROR ||
          e.status.level == diagnostic_msgs::msg::DiagnosticStatus::STALE) {
        bad_diagnostics.push_back("[" + e.status.name + "." +
                                  e.status.hardware_id + "] (" + level +
                                  "): " + e.status.message);
      } else if (e.status.level ==
                 diagnostic_msgs::msg::DiagnosticStatus::WARN) {
        warn_diagnostics.push_back("[" + e.status.name + "." +
                                   e.status.hardware_id + "] (" + level +
                                   "): " + e.status.message);
      } else {
        ok_diagnostics.push_back("[" + e.status.name + "." +
                                 e.status.hardware_id + "] (" + level +
                                 "): " + e.status.message);
      }
    }

    if (!bad_diagnostics.empty()) {
      std::ostringstream oss;

      for (const auto& diag : bad_diagnostics) {
        oss << "\n - " << diag;
      }

      RCLCPP_ERROR_THROTTLE(logger(), *node->get_clock(), 5000,
                            "Bad diagnostics:%s", oss.str().c_str());

      return BT::NodeStatus::SUCCESS;
    }

    if (!warn_diagnostics.empty()) {
      std::ostringstream oss;

      for (const auto& diag : warn_diagnostics) {
        oss << "\n - " << diag;
      }

      RCLCPP_WARN_THROTTLE(logger(), *node->get_clock(), 5000,
                           "Diagnostic warnings:%s", oss.str().c_str());
    }
    if (!ok_diagnostics.empty()) {
      std::ostringstream oss;

      for (const auto& diag : ok_diagnostics) {
        oss << "\n - " << diag;
      }

      RCLCPP_INFO_THROTTLE(logger(), *node->get_clock(), 5000,
                           "Diagnostics OK:%s", oss.str().c_str());
    }

    return BT::NodeStatus::FAILURE;
  }

  /**
   * @brief don't latch the last message, check publish time instead.
   * @return false.
   */
  bool latchLastMessage() const override { return false; }

 private:
  /// Vector of diagnostics to monitor
  std::vector<std::string> diagnostics_;
  /// Map of diagnostics with latest message
  std::map<std::string, Entry> latest_diag_;
};
}  // namespace alliander_behavior
