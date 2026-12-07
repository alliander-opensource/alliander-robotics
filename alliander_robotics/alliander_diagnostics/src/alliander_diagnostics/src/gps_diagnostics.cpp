// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "gps_diagnostics.hpp"

#include <sys/resource.h>

#include <rclcpp/executors/multi_threaded_executor.hpp>
#include <rclcpp/node_options.hpp>

#include "base_diagnostics.hpp"

GpsDiagnostics::GpsDiagnostics(rclcpp::Node::SharedPtr node,
                               const DiagnosticsConfig& config)
    : Diagnostics(node, config) {
  // Register timeouts
  warning_timeout_ = std::chrono::milliseconds(config.warning_timeout);
  error_timeout_ = std::chrono::milliseconds(config.error_timeout);
  stale_timeout_ = std::chrono::milliseconds(config.stale_timeout);
}

void GpsDiagnostics::processMessage(const sensor_msgs::msg::NavSatFix& msg) {
  latest_covariance =
      fmax(msg.position_covariance[0], msg.position_covariance[4]);
  latest_fix_status = msg.status.status;
}

void GpsDiagnostics::evaluate(rclcpp::Time now) {
  evaluateDiagnostics(now);
  std::lock_guard<std::mutex> lock(mutex_);

  status_.values.clear();

  if (status_.level != diagnostic_msgs::msg::DiagnosticStatus::OK) {
    return;
  }

  if (latest_fix_status < 0) {
    // According to the GPS data, the signal is lost
    status_.level = diagnostic_msgs::msg::DiagnosticStatus::ERROR;
    status_.message = "GPS signal lost";
  } else if (latest_covariance > gps_covariance_warn_val) {
    // High covariance detected
    status_.level = diagnostic_msgs::msg::DiagnosticStatus::WARN;
    status_.message = "Warning: high covariance";

    // Handle all "high covariance" escalations
    if (latest_covariance > gps_covariance_stale_val) {
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::STALE;
      status_.message = "Stale: extreme high covariance";
    } else if (latest_covariance > gps_covariance_error_val) {
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::ERROR;
      status_.message = "Error: high covariance";
    }

  } else {
    // GPS data is OK
    status_.level = diagnostic_msgs::msg::DiagnosticStatus::OK;
    status_.message = "GPS OK";
  }

  diagnostic_msgs::msg::KeyValue kv;
  kv.key = "GPS Position Covariance";
  kv.value = std::to_string(latest_covariance);

  status_.values.push_back(kv);
}
