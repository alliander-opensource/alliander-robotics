// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

#ifndef BASE_DIAGNOSTICS_HPP_
#define BASE_DIAGNOSTICS_HPP_

#include <rcl/time.h>

#include <chrono>
#include <cstdint>
#include <diagnostic_msgs/msg/diagnostic_status.hpp>
#include <mutex>
#include <rclcpp/rclcpp.hpp>
#include <rclcpp/timer.hpp>

/**
 * @brief Enum indicating QoS for subscribers.
 */
enum class QoS : std::uint8_t { SensorData, Reliable };

/**
 * @brief Configuration for a diagnostics instance.
 */
struct DiagnosticsConfig {
  /// Name of the diagnostic component.
  std::string name;

  /// Identifier of the associated hardware.
  std::string hardware_id;

  /// Topic to subscribe to for diagnostics.
  std::string topic;

  /// Timeout before reporting a warning, in milliseconds.
  uint32_t warning_timeout;

  /// Timeout before reporting an error, in milliseconds.
  uint32_t error_timeout;

  /// Timeout before reporting a stale status, in milliseconds.
  uint32_t stale_timeout;

  /// QoS settings for topic (use Reliable for large messages).
  QoS qos;
};

/**
 * @brief Base interface for diagnostic modules.
 *
 * Provides a common interface for evaluating diagnostics and retrieving
 * their current status, independent of the monitored message type.
 */
class BaseDiagnostics {
 public:
  virtual ~BaseDiagnostics() = default;

  /**
   * @brief Evaluate the current diagnostic status.
   * @param now Current time used for evaluating diagnostics.
   */
  virtual void evaluate(rclcpp::Time now) = 0;

  /**
   * @brief Retrieve the current diagnostic status.
   * @return Copy of the diagnostic status message.
   */
  virtual diagnostic_msgs::msg::DiagnosticStatus get_status() = 0;
};

/**
 * @brief Generic diagnostics implementation for ROS 2 topics.
 *
 * Monitors message reception and evaluates the time since the last
 * received message against configurable escalation timeouts.
 * Derived classes can implement additional message-specific checks
 * by overriding processMessage().
 *
 * @tparam T ROS 2 message type to monitor.
 */
template <typename T>
class Diagnostics : public BaseDiagnostics {
 public:
  /**
   * @brief Construct a diagnostics instance and subscribe to its topic.
   * @param node ROS 2 node used for subscriptions and logging.
   * @param config Configuration containing topic, identifiers and timeouts.
   */
  Diagnostics(rclcpp::Node::SharedPtr node, const DiagnosticsConfig& config)
      : BaseDiagnostics(),
        node_(std::move(node)),
        warning_timeout_(std::chrono::milliseconds(config.warning_timeout)),
        error_timeout_(std::chrono::milliseconds(config.error_timeout)),
        stale_timeout_(std::chrono::milliseconds(config.stale_timeout)) {
    status_.name = config.name;
    status_.hardware_id = config.hardware_id;

    RCLCPP_INFO(node_->get_logger(),
                "Adding diagnostics\n"
                " - name: %s\n"
                " - hardware_id: %s\n"
                " - topic: %s\n"
                " - warning timeout: %u ms\n"
                " - error timeout: %u ms\n"
                " - stale timeout: %u ms\n"
                " - QoS (0 = SensorData, 1 = Reliable): %hhu",
                config.name.c_str(), config.hardware_id.c_str(),
                config.topic.c_str(), config.warning_timeout,
                config.error_timeout, config.stale_timeout,
                static_cast<std::uint8_t>(config.qos));

    rclcpp::QoS qos = rclcpp::SensorDataQoS();
    if (config.qos == QoS::Reliable) {
      qos.reliable();
    }
    sub_ = node_->create_subscription<T>(
        config.topic, qos,
        [this](const typename T::SharedPtr msg) { callback(msg); });
  }

  /**
   * @brief Evaluate the monitored data and update the diagnostic status.
   * @param now Current time used for evaluating diagnostics.
   */
  void evaluate(rclcpp::Time now) override { evaluateDiagnostics(now); }

  /**
   * @brief Evaluate message reception timeouts and update the status.
   *
   * Reports STALE if no message has been received or the stale timeout
   * is exceeded. Otherwise, escalates through ERROR, WARN and OK
   * based on the configured timeouts.
   *
   * @param now Current time used for evaluating diagnostics.
   */
  void evaluateDiagnostics(rclcpp::Time now) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!msg_received_) {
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
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::WARN;
      status_.message = "Warning: message timeout (" +
                        std::to_string(since_last.seconds()) +
                        " seconds since last)";
    } else {
      status_.level = diagnostic_msgs::msg::DiagnosticStatus::OK;
      status_.message = "Message rate OK";
    }
  }

  /**
   * @brief Retrieve the current diagnostic status.
   * @return Thread-safe copy of the diagnostic status message.
   */
  diagnostic_msgs::msg::DiagnosticStatus get_status() override {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_;
  }

 protected:
  /**
   * @brief Process an incoming message and update reception information.
   *
   * Records the reception time using a steady clock and invokes
   * processMessage() for additional message-specific diagnostics.
   *
   * @param msg Received ROS 2 message.
   */
  void callback(const typename T::SharedPtr msg) {
    std::lock_guard<std::mutex> lock(mutex_);

    RCLCPP_INFO_ONCE(node_->get_logger(), "%s diagnostics received.",
                     status_.hardware_id.c_str());

    msg_received_ = true;

    // Use a steady clock to avoid mixing ROS and system time.
    latest_msg_time_ = steady_clock_.now();

    processMessage(*msg);
  }

  /**
   * @brief Perform additional message-specific diagnostic checks.
   *
   * Can be overridden by derived classes to evaluate message contents.
   * Called with mutex_ already locked; implementations must not
   * acquire the same mutex again.
   *
   * @param msg Received message to evaluate.
   */
  virtual void processMessage(const T& msg) {
    // Default implementation: no additional diagnostics.
  }

  /// Current diagnostic status message.
  diagnostic_msgs::msg::DiagnosticStatus status_;

  /// ROS 2 node used for subscriptions and logging.
  rclcpp::Node::SharedPtr node_;

  /// Subscription to the monitored topic.
  typename rclcpp::Subscription<T>::SharedPtr sub_;

  /// Steady clock used for message reception timestamps.
  rclcpp::Clock steady_clock_{RCL_STEADY_TIME};

  /// Timestamp of the most recently received message.
  rclcpp::Time latest_msg_time_{0, 0, RCL_STEADY_TIME};

  /// Whether at least one message has been received.
  bool msg_received_{false};

  /// Mutex protecting diagnostic state and message processing.
  std::mutex mutex_;

  /// Maximum message age before reporting a warning.
  rclcpp::Duration warning_timeout_;

  /// Maximum message age before reporting an error.
  rclcpp::Duration error_timeout_;

  /// Maximum message age before reporting a stale status.
  rclcpp::Duration stale_timeout_;
};

#endif  // BASE_DIAGNOSTICS_HPP_
