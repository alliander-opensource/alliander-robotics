// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef GPS_DIAGNOSTICS_HPP_
#define GPS_DIAGNOSTICS_HPP_

#include <sensor_msgs/msg/nav_sat_fix.hpp>

#include "base_diagnostics.hpp"

/**
 * @brief Diagnostic module for monitoring GPS health.
 *
 * This class subscribes to a NavSatFix topic and evaluates the
 * quality and availability of the GPS signal. The diagnostic status
 * is updated based on message reception, covariance values, and
 * fix status.
 */
class GpsDiagnostics : public Diagnostics<sensor_msgs::msg::NavSatFix> {
 public:
  /**
   * @brief Construct a GPSDiagnostics instance.
   * @param node The ROS2 node to attach to.
   * @param config Configuration for the GPS diagnostics.
   */
  GpsDiagnostics(rclcpp::Node::SharedPtr node, const DiagnosticsConfig& config);

 protected:
  /**
   * @brief Evaluate GPS-specific diagnostics from a received message.
   * @param msg GPS message to evaluate.
   */
  void processMessage(const sensor_msgs::msg::NavSatFix& msg) override;

 private:
  /// Covariance value from latest received GPS data
  double latest_covariance = 0.0;
  /// Fix status from latest received GPS data
  int latest_fix_status = -1;

  /// The warning threshold of the GPS covariance value
  double gps_covariance_warn_val = 2.0;
  /// The error threshold of the GPS covariance value
  double gps_covariance_error_val = 10.0;
  /// The stale threshold of the GPS covariance value
  double gps_covariance_stale_val = 100.0;

  /**
   * @brief Evaluate the monitored data and update the diagnostic status.
   * @param now current time.
   */
  void evaluate(rclcpp::Time now) override;
};

#endif  // GPS_DIAGNOSTICS_HPP_
