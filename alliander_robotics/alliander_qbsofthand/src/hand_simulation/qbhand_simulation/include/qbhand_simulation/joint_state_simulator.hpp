// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "qbhand_interfaces/srv/get_statistics.hpp"
#include "qbhand_interfaces/srv/set_closure.hpp"
#include "rclcpp/rclcpp.hpp"
#include "ros_gz_interfaces/msg/contacts.hpp"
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
   * @brief Tracks measured hand positions and velocities from ros2_control.
   * @param message Joint state message published by ros2_control.
   */
  void on_joint_states(const sensor_msgs::msg::JointState::SharedPtr message);

  /** @brief Handles contact information from Gazebo.
   * @param message Contact message from Gazebo.
   */
  void on_contacts(const ros_gz_interfaces::msg::Contacts::SharedPtr message);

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

  /** @brief Name of the independent synergy command joint. */
  std::string command_joint_;
  /** @brief Full-stroke duration at 100% speed in seconds. */
  double full_stroke_duration_{1.1};
  /** @brief Proportional PD gain in Nm/rad. */
  double finger_stiffness_{0.3};
  /** @brief Derivative PD gain in Nm*s/rad. */
  double finger_damping_{0.0005};
  /** @brief Maximum per-joint effort magnitude in Nm. */
  double max_finger_effort_{0.25};
  /** @brief Startup effort ramp duration in seconds. */
  double effort_ramp_duration_{1.0};
  /** @brief Whether effort commands are active. */
  bool effort_enabled_{true};
  /** @brief Timestamp when the effort ramp started. */
  std::chrono::steady_clock::time_point effort_ramp_start_{};
  /** @brief Configured maximum motor current in mA. */
  int64_t current_limit_ma_{0};
  /** @brief Calibration input points in [0, 100] percent. */
  std::vector<double> hardware_position_percent_points_;
  /** @brief Calibration output points in radians. */
  std::vector<double> synergy_position_radians_points_;
  /** @brief Last accepted closure command in percent. */
  double commanded_closure_percent_{0.0};
  /** @brief Last accepted speed command in percent. */
  double commanded_speed_percent_{0.0};
  /** @brief Active current ceiling in mA. */
  uint32_t commanded_current_limit_ma_{0};
  /** @brief Movable URDF joints keyed by name. */
  std::map<std::string, JointInfo> joints_;
  /** @brief Sorted list of all movable joint names. */
  std::vector<std::string> joint_order_;
  /** @brief Sorted effort-controlled joint names. */
  std::vector<std::string> effort_joint_order_;
  /** @brief Sorted position-controlled joint names. */
  std::vector<std::string> position_joint_order_;
  /** @brief Independent joints and their URDF limits. */
  std::map<std::string, std::pair<double, double>> roots_;
  /** @brief Independent joints with mimic-constrained limits. */
  std::map<std::string, std::pair<double, double>> feasible_roots_;
  /** @brief Cached affine mappings from root joints. */
  std::map<std::string, Affine> affine_cache_;
  /** @brief Current target positions of root joints in radians. */
  std::map<std::string, double> positions_;
  /** @brief Latest measured joint positions in radians. */
  std::map<std::string, double> measured_positions_;
  /** @brief Latest measured joint velocities in rad/s. */
  std::map<std::string, double> measured_velocities_;
  /** @brief Distinct finger links in contact during the active close. */
  std::set<std::string> contacted_finger_links_;
  /** @brief Active root-joint trajectories keyed by name. */
  std::map<std::string, Motion> motions_;
  /** @brief Cycle-detection set used during mimic resolution. */
  std::map<std::string, bool> visiting_;
  /** @brief Joint state publisher. */
  rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr publisher_;
  /** @brief Effort controller command publisher. */
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr
      command_publisher_;
  /** @brief Position controller command publisher. */
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr
      position_command_publisher_;
  /** @brief Measured joint state subscriber. */
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr
      joint_state_subscription_;
  /** @brief Gazebo contacts reported by QBHand collision sensors. */
  rclcpp::Subscription<ros_gz_interfaces::msg::Contacts>::SharedPtr
      contact_subscription_;
  /** @brief Closure command service server. */
  rclcpp::Service<qbhand_interfaces::srv::SetClosure>::SharedPtr
      set_closure_service_;
  /** @brief Hand statistics service server. */
  rclcpp::Service<qbhand_interfaces::srv::GetStatistics>::SharedPtr
      get_statistics_service_;
  /** @brief Motion stop service server. */
  rclcpp::Service<std_srvs::srv::Empty>::SharedPtr stop_service_;
  /** @brief Periodic state and command update timer. */
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace qbhand_simulation
