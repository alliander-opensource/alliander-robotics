// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "diagnostics_node.hpp"

#include "base_diagnostics.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

DiagnosticsNode::DiagnosticsNode(rclcpp::Node::SharedPtr node) : node_(node) {
  pub_diag = node_->create_publisher<diagnostic_msgs::msg::DiagnosticArray>(
      "/diagnostics", 10);

  std::vector<std::string> modules =
      node_->get_parameter("modules").as_string_array();

  for (const auto& module : modules) {
    if (module.empty()) {
      continue;
    }
    const std::string msg_type =
        node_->get_parameter(module + ".msg_type").as_string();

    DiagnosticsConfig config;
    config.name = module;
    config.hardware_id =
        node_->get_parameter(module + ".hardware_id").as_string();
    config.topic = node_->get_parameter(module + ".topic").as_string();
    config.warning_timeout =
        node_->get_parameter(module + ".warning_timeout").as_int();
    config.error_timeout =
        node_->get_parameter(module + ".error_timeout").as_int();
    config.stale_timeout =
        node_->get_parameter(module + ".stale_timeout").as_int();

    std::string qos = node_->get_parameter(module + ".qos").as_string();
    std::transform(qos.begin(), qos.end(), qos.begin(), [](unsigned char c) {
      return static_cast<char>(std::tolower(c));
    });
    if (qos == "reliable") {
      config.qos = QoS::Reliable;
    } else {
      config.qos = QoS::SensorData;
    }

    if (msg_type == "gps") {
      diagnostics_modules.push_back(
          std::make_shared<GpsDiagnostics>(node_, config));
    } else if (msg_type == "imu") {
      diagnostics_modules.push_back(
          std::make_shared<Diagnostics<sensor_msgs::msg::Imu>>(node_, config));
    } else if (msg_type == "point_cloud") {
      diagnostics_modules.push_back(
          std::make_shared<Diagnostics<sensor_msgs::msg::PointCloud2>>(node_,
                                                                       config));
    } else if (msg_type == "compressed_image") {
      diagnostics_modules.push_back(
          std::make_shared<Diagnostics<sensor_msgs::msg::CompressedImage>>(
              node_, config));
    } else if (msg_type == "costmap") {
      diagnostics_modules.push_back(
          std::make_shared<Diagnostics<nav2_msgs::msg::Costmap>>(node_,
                                                                 config));
    } else {
      RCLCPP_ERROR(node_->get_logger(),
                   "Unknown diagnostics msg_type '%s' for %s, skipping",
                   msg_type.c_str(), module.c_str());
      continue;
    }
    RCLCPP_INFO(node_->get_logger(), "%s diagnostics enabled on %s (%s)",
                module.c_str(), config.topic.c_str(), msg_type.c_str());
  }

  timer = node_->create_wall_timer(
      std::chrono::seconds(1),
      std::bind(&DiagnosticsNode::diagnostics_cb, this));
}

void DiagnosticsNode::diagnostics_cb() {
  diagnostic_msgs::msg::DiagnosticArray array;

  array.header.stamp = node_->now();

  for (auto& module : diagnostics_modules) {
    module->evaluate(steady_clock_.now());

    array.status.push_back(module->get_status());
  }

  pub_diag->publish(array);
}

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  rclcpp::NodeOptions node_options;
  node_options.automatically_declare_parameters_from_overrides(true);
  rclcpp::Node::SharedPtr node =
      std::make_shared<rclcpp::Node>("alliander_diagnostics", node_options);
  DiagnosticsNode diagnostics(node);
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
