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

namespace qbhand_simulation
{
    class JointStateSimulator final : public rclcpp::Node
    {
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
        struct JointInfo
        {
            std::string name;
            double lower{-std::numeric_limits<double>::infinity()};
            double upper{std::numeric_limits<double>::infinity()};
            bool has_mimic{false};
            std::string mimic_parent;
            double multiplier{1.0};
            double offset{0.0};
        };

        struct Affine
        {
            std::string root;
            double multiplier{1.0};
            double offset{0.0};
        };

        struct Motion
        {
            double start{0.0};
            double target{0.0};
            std::chrono::steady_clock::time_point start_time;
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

        std::string command_joint_;
        double full_stroke_duration_{1.1};
        int64_t current_limit_ma_{0};
        std::vector<double> hardware_position_percent_points_;
        std::vector<double> synergy_position_radians_points_;
        double commanded_position_percent_{0.0};
        double commanded_speed_percent_{0.0};
        uint32_t commanded_current_limit_ma_{0};
        std::map<std::string, JointInfo> joints_;
        std::vector<std::string> joint_order_;
        std::map<std::string, std::pair<double, double>> roots_;
        std::map<std::string, std::pair<double, double>> feasible_roots_;
        std::map<std::string, Affine> affine_cache_;
        std::map<std::string, double> positions_;
        std::map<std::string, Motion> motions_;
        std::map<std::string, bool> visiting_;
        rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr publisher_;
        rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr
        command_publisher_;
        rclcpp::Service<qbhand_interfaces::srv::SetClosure>::SharedPtr
        set_closure_service_;
        rclcpp::Service<qbhand_interfaces::srv::GetStatistics>::SharedPtr
        get_statistics_service_;
        rclcpp::Service<std_srvs::srv::Empty>::SharedPtr stop_service_;
        rclcpp::TimerBase::SharedPtr timer_;
    };
} // namespace qbhand_simulation
