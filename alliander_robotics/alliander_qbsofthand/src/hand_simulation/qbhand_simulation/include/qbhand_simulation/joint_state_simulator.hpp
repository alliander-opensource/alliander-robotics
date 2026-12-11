// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "qbhand_interfaces/srv/get_statistics.hpp"
#include "qbhand_interfaces/srv/set_closure.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "std_srvs/srv/empty.hpp"
#include "urdf/model.h"

namespace qbhand_simulation {

/**
 * @brief Simulates qbhand joint motion and exposes ROS 2 control and
 * statistics interfaces.
 *
 * The node loads an expanded URDF, evaluates mimic-joint relationships,
 * applies hardware-position calibration, and publishes simulated joint states.
 */
class JointStateSimulator final : public rclcpp::Node {
 public:
  /**
   * @brief Creates the qbhand joint-state simulator node.
   * @param options ROS node options, including optional parameter overrides.
   * @throws std::runtime_error If required parameters, the URDF, joint limits,
   * calibration, or command-joint configuration are invalid.
   * @throws std::out_of_range If a required joint or parameter-map entry is
   * missing.
   */
  explicit JointStateSimulator(
      const rclcpp::NodeOptions& options = rclcpp::NodeOptions());

 private:
  /**
   * @brief Stores the properties of a movable URDF joint.
   */
  struct JointInfo {
    /** @brief URDF joint name. */
    std::string name;
    /** @brief Effective lower joint limit in radians. */
    double lower{-std::numeric_limits<double>::infinity()};
    /** @brief Effective upper joint limit in radians. */
    double upper{std::numeric_limits<double>::infinity()};
    /** @brief True when this joint derives its position from a mimic parent. */
    bool has_mimic{false};
    /** @brief Name of the joint from which this joint inherits motion. */
    std::string mimic_parent;
    /** @brief Mimic multiplier applied to the parent joint. */
    double multiplier{1.0};
    /** @brief Mimic offset added after the multiplier is applied. */
    double offset{0.0};
  };

  /**
   * @brief Describes a joint's mapping to an independent root joint.
   */
  struct Affine {
    /** @brief Name of the independent movable root joint. */
    std::string root;
    /** @brief Product of the mimic multipliers from this joint to the root. */
    double multiplier{1.0};
    /** @brief Combined offset used to map this joint to the root. */
    double offset{0.0};
  };

  /**
   * @brief Tracks an active interpolated joint motion.
   */
  struct Motion {
    /** @brief Joint position at the start of the motion, in radians. */
    double start{0.0};
    /** @brief Target joint position, in radians. */
    double target{0.0};
    /** @brief Steady-clock time at which the motion started. */
    std::chrono::steady_clock::time_point start_time;
    /** @brief Total motion duration, in seconds. */
    double duration{0.0};
  };

  /**
   * @brief Returns whether a URDF joint has a movable type.
   * @param joint URDF joint to inspect.
   * @return True for revolute, continuous, or prismatic joints.
   */
  static bool is_movable(const urdf::Joint& joint);

  /**
   * @brief Loads movable joints and effective limits from an expanded URDF.
   * @param path Path to the expanded URDF file.
   * @throws std::runtime_error If the file, URDF, mimic graph, or feasible
   * joint limits are invalid.
   * @throws std::out_of_range If a mimic joint refers to a missing root joint.
   */
  void load_urdf(const std::string& path);

  /**
   * @brief Resolves a joint to its independent root and affine mapping.
   * @param name Movable URDF joint name.
   * @return Root joint and the multiplier and offset mapping to that joint.
   * @throws std::runtime_error If a mimic cycle or missing mimic parent exists.
   * @throws std::out_of_range If @p name is not a known movable joint.
   */
  Affine affine_for(const std::string& name);

  /**
   * @brief Estimates motion duration for a target joint position.
   * @param target Target position in radians.
   * @param speed_percent Requested speed in percent; callers must provide a
   * value in [12.5, 100].
   * @return Estimated duration in seconds.
   * @throws std::out_of_range If the configured control joint has no position.
   */
  double estimate_duration(double target, double speed_percent) const;

  /**
   * @brief Calculates current hand closure from the control-joint position.
   * @return Closure progress in [0, 100] percent.
   * @throws std::runtime_error If the control joint has no finite positive
   * range.
   * @throws std::out_of_range If the current control-joint position is absent.
   */
  double closure_percent() const;

  /**
   * @brief Calculates the magnitude of the current hand closure speed.
   * @return Nonnegative closure speed in percentage points per second.
   * @throws std::runtime_error If the control joint has no finite positive
   * range.
   */
  double get_velocity_percent() const;

  /**
   * @brief Validates the hardware-position to control-joint calibration.
   * @throws std::runtime_error If calibration arrays, endpoints, or points are
   * invalid.
   * @throws std::out_of_range If the configured control joint has no limits.
   */
  void validate_position_calibration() const;

  /**
   * @brief Maps a hardware position command to a control-joint angle.
   * @param hardware_percent Hardware position in [0, 100] percent.
   * @return Calibrated control-joint position in radians.
   */
  double map_to_joint_position(double hardware_percent) const;

  /**
   * @brief Validates and accepts a position command service request.
   * @param request Command position [0, 100] percent, speed [12.5, 100]
   * percent, and current limit [250, 400] mA.
   * @param response Command acceptance, mapped target, and estimated duration.
   * @throws std::out_of_range If simulator state for the control joint is
   * missing.
   */
  void on_set_closure(
      const std::shared_ptr<qbhand_interfaces::srv::SetClosure::Request>
          request,
      std::shared_ptr<qbhand_interfaces::srv::SetClosure::Response> response);

  /**
   * @brief Returns the current simulator statistics service response.
   * @param request Statistics service request (no fields are required).
   * @param response Closure, voltage, current limit, and closure speed.
   * @throws std::runtime_error If the control-joint range is invalid.
   * @throws std::out_of_range If required simulator state is missing.
   */
  void on_get_statistics(
      const std::shared_ptr<qbhand_interfaces::srv::GetStatistics::Request>
          request,
      std::shared_ptr<qbhand_interfaces::srv::GetStatistics::Response>
          response);

  /**
   * @brief Handles a stop service request.
   * @param request Empty stop request.
   * @param response Empty stop response.
   */
  void on_stop(const std::shared_ptr<std_srvs::srv::Empty::Request> request,
               std::shared_ptr<std_srvs::srv::Empty::Response> response);

  /**
   * @brief Evaluates a joint's position and velocity, including mimic joints.
   * @param name Movable URDF joint name.
   * @param root_positions Current positions of independent joints in radians.
   * @param root_velocities Current velocities of independent joints in radians
   * per second.
   * @param cache Cache of evaluated joint position and velocity pairs.
   * @return Joint position in radians and velocity in radians per second.
   * @throws std::out_of_range If the joint or a required root state is missing.
   */
  std::pair<double, double> evaluate_joint(
      const std::string& name,
      const std::map<std::string, double>& root_positions,
      const std::map<std::string, double>& root_velocities,
      std::map<std::string, std::pair<double, double>>& cache) const;

  /**
   * @brief Advances active motions and publishes the resulting joint states.
   * @throws std::out_of_range If an active motion has no corresponding state.
   */
  void publish_state();

  /** @brief Name of the independent URDF joint controlled by closure commands.
   */
  std::string command_joint_;
  /** @brief Nominal duration of a full closure stroke at 100 percent speed. */
  double full_stroke_duration_{1.1};
  /** @brief Maximum permitted motor current configured for the simulator. */
  int64_t current_limit_ma_{0};
  /** @brief Hardware closure percentages used for position calibration. */
  std::vector<double> hardware_position_percent_points_;
  /** @brief Control-joint positions corresponding to hardware calibration
   * points. */
  std::vector<double> synergy_position_radians_points_;
  /** @brief Last accepted hardware closure command, in percent. */
  double commanded_position_percent_{0.0};
  /** @brief Last accepted closure speed command, in percent. */
  double commanded_speed_percent_{0.0};
  /** @brief Last accepted motor-current ceiling, in milliamperes. */
  uint32_t commanded_current_limit_ma_{0};
  /** @brief Movable-joint metadata indexed by URDF joint name. */
  std::map<std::string, JointInfo> joints_;
  /** @brief Publish order for movable URDF joints. */
  std::vector<std::string> joint_order_;
  /** @brief Independent joint states used as roots for mimic calculations. */
  std::map<std::string, std::pair<double, double>> roots_;
  /** @brief Independent root joints with finite, effective movable limits. */
  std::map<std::string, std::pair<double, double>> feasible_roots_;
  /** @brief Cached mappings from each joint to its independent root joint. */
  std::map<std::string, Affine> affine_cache_;
  /** @brief Latest positions of independent root joints, in radians. */
  std::map<std::string, double> positions_;
  /** @brief Active interpolated motions indexed by root joint name. */
  std::map<std::string, Motion> motions_;
  /** @brief Joint names currently being visited while resolving mimic chains.
   */
  std::map<std::string, bool> visiting_;
  /** @brief Publisher for the simulated joint-state topic. */
  rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr publisher_;
  /** @brief Optional publisher for the simulator command topic. */
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr
      command_publisher_;
  /** @brief ROS 2 service that accepts closure commands. */
  rclcpp::Service<qbhand_interfaces::srv::SetClosure>::SharedPtr
      set_closure_service_;
  /** @brief ROS 2 service that reports simulator statistics. */
  rclcpp::Service<qbhand_interfaces::srv::GetStatistics>::SharedPtr
      get_statistics_service_;
  /** @brief ROS 2 service that stops active motions. */
  rclcpp::Service<std_srvs::srv::Empty>::SharedPtr stop_service_;
  /** @brief Timer that periodically advances motions and publishes state. */
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace qbhand_simulation
