// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef BASE_DIAGNOSTICS_HPP_
#define BASE_DIAGNOSTICS_HPP_

#include <chrono>
#include <diagnostic_msgs/msg/diagnostic_status.hpp>
#include <mutex>
#include <rclcpp/rclcpp.hpp>

/**
 * @brief Configuration for a diagnostics instance.
 */
struct DiagnosticsConfig {
  std::string name;
  std::string hardware_id;
  /// Topic name of the topic to diagnose
  std::string topic;

  /// Escalation timeouts [warning, error, stale] in milliseconds
  uint32_t warning_timeout;
  uint32_t error_timeout;
  uint32_t stale_timeout;
};

/**
 * @brief Base class for diagnostic modules.
 *
 * This class provides a common interface for evaluating and reporting
 * diagnostic status of a component. Derived classes implement the
 * evaluate() function to update the diagnostic status based on
 * monitored data.
 */
class BaseDiagnostics {
 public:
  virtual ~BaseDiagnostics() = default;
  virtual void evaluate(rclcpp::Time now) = 0;
  virtual diagnostic_msgs::msg::DiagnosticStatus get_status() = 0;
};

template <typename T>
class Diagnostics : public BaseDiagnostics {
 public:
  /**
   * @brief Construct a Diagnostics instance.
   * @param name Name of the diagnostic component.
   * @param hardware_id Identifier of the associated hardware.
   */
  Diagnostics(rclcpp::Node::SharedPtr node, const DiagnosticsConfig& config)
      : BaseDiagnostics(),
        node_(std::move(node)),
        warning_timeout_(std::chrono::milliseconds(config.warning_timeout)),
        error_timeout_(std::chrono::milliseconds(config.error_timeout)),
        stale_timeout_(std::chrono::milliseconds(config.stale_timeout)) {
    status_.name = config.name;
    status_.hardware_id = config.hardware_id;

    sub_ = node_->create_subscription<T>(
        config.topic, rclcpp::SensorDataQoS(),
        [this](const typename T::SharedPtr msg) { callback(msg); });
  }

  /**
   * @brief Evaluate the monitored data and update the diagnostic status.
   * @param now current time.
   */
  void evaluate(rclcpp::Time now) override { evaluateDiagnostics(now); };

  void evaluateDiagnostics(rclcpp::Time now) {
    if (latest_msg_time_ == rclcpp::Time(0)) {
      // Never received data
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::STALE;
      status_.message = "No data received";
      return;
    }

    rclcpp::Duration since_last = now - latest_msg_time_;

    if (since_last > stale_timeout_) {
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::STALE;
      status_.message = "Stale: message timeout (" +
                        std::to_string(since_last.seconds()) +
                        " seconds since last)";
    } else if (since_last > error_timeout_) {
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::ERROR;
      status_.message = "Error: message timeout (" +
                        std::to_string(since_last.seconds()) +
                        " seconds since last)";
    } else if (since_last > warning_timeout_) {
      // No data received in time
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::WARN;
      status_.message = "Warning: message timeout (" +
                        std::to_string(since_last.seconds()) +
                        " seconds since last)";
    } else {
      // GPS data is OK
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::OK;
      status_.message = "Message rate OK";
    }
  }

  /**
   * @brief Get the current diagnostic status.
   * @return Copy of the diagnostic status message.
   */
  diagnostic_msgs::msg::DiagnosticStatus get_status() override {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_;
  }

 protected:
  void callback(const typename T::SharedPtr msg) {
    std::lock_guard<std::mutex> lock(mutex_);

    msg_received_ = true;
    latest_msg_time_ = msg->header.stamp;

    processMessage(*msg);
  }

  virtual void processMessage(const T&) {}

  /// Current diagnostic status message.
  diagnostic_msgs::msg::DiagnosticStatus status_;

  rclcpp::Node::SharedPtr node_;
  typename rclcpp::Subscription<T>::SharedPtr sub_;
  bool msg_received_{false};
  rclcpp::Time latest_msg_time_ = rclcpp::Time(0);

  /// Mutex protecting access to the status message.
  std::mutex mutex_;

  /// Escalation timeout until status level should become a warning
  rclcpp::Duration warning_timeout_;

  /// Escalation timeout until status level should become an error
  rclcpp::Duration error_timeout_;

  /// Escalation timeout until status level should become stale
  rclcpp::Duration stale_timeout_;
};

#endif  // BASE_DIAGNOSTICS_HPP_
