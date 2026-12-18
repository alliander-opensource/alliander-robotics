// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "qbhand_simulation/joint_state_simulator.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <sstream>
#include <stdexcept>

namespace qbhand_simulation {
namespace {

constexpr double QBHAND_SYNERGY_JOINT_OFFSET = 0.1236;

}  // namespace

JointStateSimulator::JointStateSimulator(const rclcpp::NodeOptions& options)
    : rclcpp::Node("qbhand_joint_state_simulator", options) {
  const std::string urdf_path = declare_parameter<std::string>("urdf_path", "");
  const std::string service_name = declare_parameter<std::string>(
      "set_closure_service", "/qbhand_sim/set_closure");
  const std::string statistics_service_name = declare_parameter<std::string>(
      "get_statistics_service", "/qbhand_sim/get_statistics");
  const std::string stop_service_name =
      declare_parameter<std::string>("stop_service", "/qbhand_sim/stop");
  const std::string states_topic =
      declare_parameter<std::string>("joint_states_topic", "/joint_states");
  const std::string command_topic =
      declare_parameter<std::string>("command_topic", "");
  const std::string position_command_topic =
      declare_parameter<std::string>("position_command_topic", "");
  const std::string measured_states_topic = declare_parameter<std::string>(
      "measured_joint_states_topic", "/joint_states");
  const std::string contact_topic =
      declare_parameter<std::string>("contact_topic", "");
  const double finger_stiffness =
      declare_parameter<double>("finger_stiffness", 0.3);
  const double finger_damping =
      declare_parameter<double>("finger_damping", 0.0005);
  max_finger_effort_ = declare_parameter<double>("max_finger_effort", 0.25);
  effort_ramp_duration_ =
      declare_parameter<double>("effort_ramp_duration", 1.0);
  if (finger_stiffness <= 0.0 || finger_damping < 0.0) {
    throw std::runtime_error(
        "finger_stiffness must be positive and finger_damping nonnegative.");
  }
  if (max_finger_effort_ <= 0.0 || effort_ramp_duration_ <= 0.0) {
    throw std::runtime_error(
        "max_finger_effort and effort_ramp_duration must be positive.");
  }
  finger_stiffness_ = finger_stiffness;
  finger_damping_ = finger_damping;
  const double publish_rate = declare_parameter<double>("publish_rate", 200.0);

  command_joint_ =
      declare_parameter<std::string>("command_joint", "qbhand_synergy_joint");
  full_stroke_duration_ =
      declare_parameter<double>("full_stroke_duration", 1.1);
  current_limit_ma_ = declare_parameter<int64_t>("current_limit_ma", 400);
  hardware_position_percent_points_ = declare_parameter<std::vector<double>>(
      "hardware_position_percent_points", {0.0, 100.0});

  if (urdf_path.empty()) {
    throw std::runtime_error(
        "Set the required urdf_path parameter to an expanded URDF file.");
  }
  if (publish_rate <= 0.0 || full_stroke_duration_ <= 0.0) {
    throw std::runtime_error(
        "publish_rate and full_stroke_duration must be positive.");
  }
  if (current_limit_ma_ < 250 || current_limit_ma_ > 400) {
    throw std::runtime_error(
        "current_limit_ma must be between 250 and 400 mA for this API.");
  }
  // Apply the configured current ceiling from the first control update so the
  // hand starts with a supported pose instead of gravity-free joint commands.
  commanded_current_limit_ma_ = static_cast<uint32_t>(current_limit_ma_);
  load_urdf(urdf_path);
  for (const auto& name : joint_order_) {
    if (name == command_joint_) {
      position_joint_order_.push_back(name);
    } else {
      effort_joint_order_.push_back(name);
    }
  }
  if (roots_.find(command_joint_) == roots_.end()) {
    std::ostringstream available;
    for (const auto& item : roots_) {
      if (available.tellp() > 0) {
        available << ", ";
      }
      available << item.first;
    }
    throw std::runtime_error("command_joint '" + command_joint_ +
                             "' is not an independent movable joint. "
                             "Available command joints: " +
                             available.str());
  }

  synergy_position_radians_points_ = declare_parameter<std::vector<double>>(
      "synergy_position_radians_points",
      {roots_.at(command_joint_).first, roots_.at(command_joint_).second});
  validate_position_calibration();

  const double initial_position = declare_parameter<double>(
      "initial_position_radians", roots_.at(command_joint_).first);
  const auto command_limits = roots_.at(command_joint_);
  if (!std::isfinite(initial_position) ||
      initial_position < command_limits.first ||
      initial_position > command_limits.second) {
    throw std::runtime_error(
        "initial_position_radians must be within the command joint's "
        "feasible URDF limits.");
  }

  for (const auto& item : roots_) {
    positions_[item.first] = item.second.first;
  }
  positions_[command_joint_] = initial_position;

  if (!states_topic.empty()) {
    publisher_ =
        create_publisher<sensor_msgs::msg::JointState>(states_topic, 10);
  }
  if (!command_topic.empty()) {
    command_publisher_ =
        create_publisher<std_msgs::msg::Float64MultiArray>(command_topic, 10);
  }
  if (!position_command_topic.empty()) {
    position_command_publisher_ =
        create_publisher<std_msgs::msg::Float64MultiArray>(
            position_command_topic, 10);
  }
  if (!measured_states_topic.empty()) {
    joint_state_subscription_ =
        create_subscription<sensor_msgs::msg::JointState>(
            measured_states_topic, 10,
            std::bind(&JointStateSimulator::on_joint_states, this,
                      std::placeholders::_1));
  }
  if (!contact_topic.empty()) {
    contact_subscription_ =
        create_subscription<ros_gz_interfaces::msg::Contacts>(
            contact_topic, 50,
            std::bind(&JointStateSimulator::on_contacts, this,
                      std::placeholders::_1));
  }
  set_closure_service_ = create_service<qbhand_interfaces::srv::SetClosure>(
      service_name, std::bind(&JointStateSimulator::on_set_closure, this,
                              std::placeholders::_1, std::placeholders::_2));
  get_statistics_service_ =
      create_service<qbhand_interfaces::srv::GetStatistics>(
          statistics_service_name,
          std::bind(&JointStateSimulator::on_get_statistics, this,
                    std::placeholders::_1, std::placeholders::_2));
  stop_service_ = create_service<std_srvs::srv::Empty>(
      stop_service_name,
      std::bind(&JointStateSimulator::on_stop, this, std::placeholders::_1,
                std::placeholders::_2));
  effort_enabled_ = true;
  effort_ramp_start_ = std::chrono::steady_clock::now();
  timer_ =
      create_wall_timer(std::chrono::duration<double>(1.0 / publish_rate),
                        std::bind(&JointStateSimulator::publish_state, this));

  const std::pair<double, double> limits = roots_.at(command_joint_);
  RCLCPP_INFO(get_logger(),
              "Publishing %zu movable joints on %s; %s controls %s in [%.4f, "
              "%.4f] rad. "
              "Nominal full-stroke time %.2f s at 100%% speed; configured "
              "current ceiling %lld mA.",
              joint_order_.size(), states_topic.c_str(), service_name.c_str(),
              command_joint_.c_str(), limits.first, limits.second,
              full_stroke_duration_, static_cast<long long>(current_limit_ma_));
  RCLCPP_INFO(get_logger(), "Initial %s position: %.4f rad.",
              command_joint_.c_str(), initial_position);
  RCLCPP_INFO(get_logger(),
              "Finger targets follow URDF mimic relations through compliant "
              "effort control (Kp %.3f Nm/rad, Kd %.3f Nm s/rad, max %.3f Nm).",
              finger_stiffness_, finger_damping_, max_finger_effort_);
  RCLCPP_INFO(get_logger(),
              "Hardware position calibration maps 0-100%% to %s limits [%.4f, "
              "%.4f] rad.",
              command_joint_.c_str(), roots_.at(command_joint_).first,
              roots_.at(command_joint_).second);
}

void JointStateSimulator::on_stop(
    const std::shared_ptr<std_srvs::srv::Empty::Request> request,
    std::shared_ptr<std_srvs::srv::Empty::Response> response) {
  (void)request;
  (void)response;

  motions_.clear();
  RCLCPP_INFO(get_logger(), "Stopped all joint motions.");
}

void JointStateSimulator::on_joint_states(
    const sensor_msgs::msg::JointState::SharedPtr message) {
  const size_t count = std::min(message->name.size(), message->position.size());
  for (size_t i = 0; i < count; ++i) {
    if (joints_.find(message->name[i]) == joints_.end()) {
      continue;
    }
    measured_positions_[message->name[i]] = message->position[i];
    if (i < message->velocity.size()) {
      measured_velocities_[message->name[i]] = message->velocity[i];
    }
  }
}

void JointStateSimulator::on_contacts(
    const ros_gz_interfaces::msg::Contacts::SharedPtr message) {
  const auto finger_link = [](const std::string& collision_name) {
    const size_t start = collision_name.find("qbhand_");
    if (start == std::string::npos) {
      return std::string{};
    }
    const size_t end = collision_name.find("::", start);
    const std::string link = collision_name.substr(
        start, end == std::string::npos ? std::string::npos : end - start);
    if (link.find("_link") == std::string::npos ||
        (link.find("thumb") == std::string::npos &&
         link.find("index") == std::string::npos &&
         link.find("middle") == std::string::npos &&
         link.find("ring") == std::string::npos &&
         link.find("little") == std::string::npos)) {
      return std::string{};
    }
    return link;
  };

  const auto motion = motions_.find(command_joint_);
  if (motion == motions_.end() ||
      motion->second.target <= motion->second.start) {
    return;
  }

  for (const auto& contact : message->contacts) {
    const std::string first = finger_link(contact.collision1.name);
    const std::string second = finger_link(contact.collision2.name);
    if (!first.empty() && second.empty()) {
      contacted_finger_links_.insert(first);
    } else if (!second.empty() && first.empty()) {
      contacted_finger_links_.insert(second);
    }
  }

  const bool thumb_contact =
      std::any_of(contacted_finger_links_.begin(),
                  contacted_finger_links_.end(), [](const std::string& name) {
                    return name.find("thumb") != std::string::npos;
                  });
  const bool opposing_contact =
      std::any_of(contacted_finger_links_.begin(),
                  contacted_finger_links_.end(), [](const std::string& name) {
                    return name.find("thumb") == std::string::npos;
                  });
  if (!thumb_contact || !opposing_contact) {
    return;
  }

  motions_.erase(command_joint_);
  commanded_closure_percent_ = closure_percent();
  RCLCPP_INFO(get_logger(),
              "Stopped hand closure at %.1f%% after Gazebo contact between "
              "the thumb and opposing fingers.",
              commanded_closure_percent_);
  contacted_finger_links_.clear();
}

bool JointStateSimulator::is_movable(const urdf::Joint& joint) {
  return joint.type == urdf::Joint::REVOLUTE ||
         joint.type == urdf::Joint::CONTINUOUS ||
         joint.type == urdf::Joint::PRISMATIC;
}

void JointStateSimulator::load_urdf(const std::string& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("Could not open expanded URDF: " + path);
  }
  std::stringstream buffer;
  buffer << input.rdbuf();

  urdf::Model model;
  if (!model.initString(buffer.str())) {
    throw std::runtime_error("URDF parser rejected: " + path);
  }

  for (const auto& entry : model.joints_) {
    const urdf::Joint& joint = *entry.second;
    if (!is_movable(joint)) {
      continue;
    }

    JointInfo info;
    info.name = joint.name;
    if (joint.type == urdf::Joint::CONTINUOUS) {
      info.lower = -INFINITY;
      info.upper = INFINITY;
    } else if (joint.limits) {
      info.lower = joint.limits->lower;
      info.upper = joint.limits->upper;
    } else {
      throw std::runtime_error("Movable joint '" + joint.name +
                               "' has no URDF limits.");
    }
    if (joint.mimic) {
      info.has_mimic = true;
      info.mimic_parent = joint.mimic->joint_name;
      info.multiplier = joint.mimic->multiplier;
      info.offset = joint.mimic->offset;
    }
    joints_.emplace(info.name, info);
    joint_order_.push_back(info.name);
    if (!info.has_mimic) {
      roots_.emplace(info.name, std::make_pair(info.lower, info.upper));
    }
  }
  if (joints_.empty() || roots_.empty()) {
    throw std::runtime_error(
        "URDF contains no movable joints or independent movable joints.");
  }

  // Keep the effort command order stable and shared with the controller YAML.
  std::sort(joint_order_.begin(), joint_order_.end());

  for (const auto& item : joints_) {
    (void)affine_for(item.first);
  }

  feasible_roots_ = roots_;
  for (const auto& item : joints_) {
    const JointInfo& joint = item.second;
    const Affine affine = affine_cache_.at(item.first);
    if (std::isinf(joint.lower) && std::isinf(joint.upper)) {
      continue;
    }
    if (std::abs(affine.multiplier) < 1e-12) {
      if (affine.offset < joint.lower || affine.offset > joint.upper) {
        throw std::runtime_error("Mimic offset for '" + item.first +
                                 "' exceeds its URDF limits.");
      }
      continue;
    }

    const double first = (joint.lower - affine.offset) / affine.multiplier;
    const double second = (joint.upper - affine.offset) / affine.multiplier;
    std::pair<double, double>& bounds = feasible_roots_.at(affine.root);
    bounds.first = std::max(bounds.first, std::min(first, second));
    bounds.second = std::min(bounds.second, std::max(first, second));
  }

  const auto invalid = std::find_if(
      feasible_roots_.begin(), feasible_roots_.end(),
      [](const auto& item) { return item.second.first > item.second.second; });
  if (invalid != feasible_roots_.end()) {
    throw std::runtime_error("Mimic limits leave no feasible range for '" +
                             invalid->first + "'.");
  }

  roots_ = feasible_roots_;
}

JointStateSimulator::Affine JointStateSimulator::affine_for(
    const std::string& name) {
  const auto cached = affine_cache_.find(name);
  if (cached != affine_cache_.end()) {
    return cached->second;
  }
  if (visiting_.find(name) != visiting_.end()) {
    throw std::runtime_error("Mimic cycle detected at joint '" + name + "'.");
  }
  visiting_[name] = true;

  const JointInfo& joint = joints_.at(name);
  Affine affine;
  if (!joint.has_mimic) {
    affine = Affine{name, 1.0, 0.0};
  } else {
    if (joints_.find(joint.mimic_parent) == joints_.end()) {
      throw std::runtime_error("Joint '" + name +
                               "' mimics missing movable joint '" +
                               joint.mimic_parent + "'.");
    }
    const Affine parent = affine_for(joint.mimic_parent);
    affine = Affine{parent.root, joint.multiplier * parent.multiplier,
                    joint.multiplier * parent.offset + joint.offset};
  }

  visiting_.erase(name);
  affine_cache_[name] = affine;
  return affine;
}

double JointStateSimulator::estimate_duration(double target,
                                              double speed_percent) const {
  const double current = positions_.at(command_joint_);
  const double delta = std::abs(target - current);
  if (delta < 1e-9) {
    return 0.0;
  }
  const std::pair<double, double> bounds = roots_.at(command_joint_);
  const double span = bounds.second - bounds.first;
  const double full_stroke_at_speed =
      full_stroke_duration_ * 100.0 / speed_percent;
  return std::isfinite(span)
             ? full_stroke_at_speed * delta / std::max(span, 1e-9)
             : full_stroke_at_speed;
}

double JointStateSimulator::closure_percent() const {
  const std::pair<double, double> limits = roots_.at(command_joint_);
  const double span = limits.second - limits.first;
  if (!std::isfinite(span) || span <= 0.0) {
    throw std::runtime_error("Command joint has no finite closure range.");
  }
  const double position = positions_.at(command_joint_);
  // The simulator's percent calibration describes the synergy range before
  // applying the fixed offset present in the combined robot URDF.
  const double fraction =
      (position - QBHAND_SYNERGY_JOINT_OFFSET - limits.first) / span;
  return 100.0 * std::clamp(fraction, 0.0, 1.0);
}

double JointStateSimulator::get_velocity_percent() const {
  const auto motion_iter = motions_.find(command_joint_);
  if (motion_iter == motions_.end() || motion_iter->second.duration <= 0.0) {
    return 0.0;
  }

  const Motion& motion = motion_iter->second;
  const double elapsed =
      std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                    motion.start_time)
          .count();
  const double t = std::clamp(elapsed / motion.duration, 0.0, 1.0);
  const double joint_velocity =
      (motion.target - motion.start) * (6.0 * t * (1.0 - t)) / motion.duration;
  const std::pair<double, double> limits = roots_.at(command_joint_);
  const double span = limits.second - limits.first;
  if (!std::isfinite(span) || span <= 0.0) {
    throw std::runtime_error("Command joint has no finite closure range.");
  }
  return 100.0 * std::abs(joint_velocity) / span;
}

void JointStateSimulator::validate_position_calibration() const {
  if (hardware_position_percent_points_.size() < 2 ||
      hardware_position_percent_points_.size() !=
          synergy_position_radians_points_.size()) {
    throw std::runtime_error(
        "Position calibration arrays must have equal lengths of at least two "
        "points.");
  }
  if (hardware_position_percent_points_.front() != 0.0 ||
      hardware_position_percent_points_.back() != 100.0) {
    throw std::runtime_error(
        "Hardware position calibration must cover exactly [0, 100] percent.");
  }
  const std::pair<double, double> limits = roots_.at(command_joint_);
  constexpr double LIMIT_TOLERANCE = 1e-6;
  if (std::abs(synergy_position_radians_points_.front() - limits.first) >
          LIMIT_TOLERANCE ||
      std::abs(synergy_position_radians_points_.back() - limits.second) >
          LIMIT_TOLERANCE) {
    throw std::runtime_error(
        "Calibration endpoints must equal the effective URDF limits for "
        "command_joint.");
  }
  for (size_t i = 0; i < hardware_position_percent_points_.size(); ++i) {
    if (!std::isfinite(hardware_position_percent_points_[i]) ||
        !std::isfinite(synergy_position_radians_points_[i])) {
      throw std::runtime_error("Position calibration values must be finite.");
    }
    if (i > 0 && (hardware_position_percent_points_[i] <=
                      hardware_position_percent_points_[i - 1] ||
                  synergy_position_radians_points_[i] <=
                      synergy_position_radians_points_[i - 1])) {
      throw std::runtime_error(
          "Position calibration points must be strictly increasing.");
    }
  }
}

double JointStateSimulator::map_to_joint_position(
    double hardware_percent) const {
  const auto upper = std::upper_bound(hardware_position_percent_points_.begin(),
                                      hardware_position_percent_points_.end(),
                                      hardware_percent);
  if (upper == hardware_position_percent_points_.begin()) {
    return synergy_position_radians_points_.front();
  }
  if (upper == hardware_position_percent_points_.end()) {
    return synergy_position_radians_points_.back();
  }
  const size_t right =
      static_cast<size_t>(upper - hardware_position_percent_points_.begin());
  const size_t left = right - 1;
  const double ratio =
      (hardware_percent - hardware_position_percent_points_[left]) /
      (hardware_position_percent_points_[right] -
       hardware_position_percent_points_[left]);
  return synergy_position_radians_points_[left] +
         ratio * (synergy_position_radians_points_[right] -
                  synergy_position_radians_points_[left]);
}

void JointStateSimulator::on_set_closure(
    const std::shared_ptr<qbhand_interfaces::srv::SetClosure::Request> request,
    std::shared_ptr<qbhand_interfaces::srv::SetClosure::Response> response) {
  response->accepted = false;
  response->accepted_position = 0.0;
  response->estimated_duration_sec = 0.0;

  if (!std::isfinite(request->position) || request->position < 0.0 ||
      request->position > 100.0) {
    response->message = "position must be finite and within [0, 100] percent";
    return;
  }
  if (!std::isfinite(request->speed) || request->speed < 12.5 ||
      request->speed > 100.0) {
    response->message =
        "speed must be within [12.5, 100] percent for qbSoftHandIndustryAPI";
    return;
  }
  if (request->max_current_ma < 250 || request->max_current_ma > 400) {
    response->message =
        "max_current_ma must be within [250, 400] mA for qbSoftHandIndustryAPI";
    return;
  }
  if (request->max_current_ma > static_cast<uint32_t>(current_limit_ma_)) {
    response->message =
        "max_current_ma exceeds the configured current_limit_ma";
    return;
  }

  const double target_position =
      map_to_joint_position(request->position) + QBHAND_SYNERGY_JOINT_OFFSET;

  const double current = positions_.at(command_joint_);
  const double duration = estimate_duration(target_position, request->speed);
  commanded_closure_percent_ = request->position;
  commanded_speed_percent_ = request->speed;
  commanded_current_limit_ma_ = request->max_current_ma;
  contacted_finger_links_.clear();
  if (!effort_enabled_) {
    effort_enabled_ = true;
    effort_ramp_start_ = std::chrono::steady_clock::now();
  }
  if (duration <= 0.0) {
    motions_.erase(command_joint_);
  } else {
    motions_[command_joint_] = Motion{
        current, target_position, std::chrono::steady_clock::now(), duration};
  }

  response->accepted = true;
  response->accepted_position = request->position;
  response->estimated_duration_sec = duration;
  response->message =
      "accepted; hardware position " + std::to_string(request->position) +
      "% maps to " + command_joint_ + " " + std::to_string(target_position) +
      " rad within its calibrated URDF limits; current ceiling " +
      std::to_string(request->max_current_ma) + " mA effort ceiling recorded";
  RCLCPP_INFO(
      get_logger(),
      "Accepted set_closure: hardware %.2f%% -> %s %.4f rad at %.2f%% speed, "
      "current cap %u mA, "
      "estimated duration %.3f s.",
      request->position, command_joint_.c_str(), target_position,
      request->speed, request->max_current_ma, duration);
}

void JointStateSimulator::on_get_statistics(
    const std::shared_ptr<qbhand_interfaces::srv::GetStatistics::Request>,
    std::shared_ptr<qbhand_interfaces::srv::GetStatistics::Response> response) {
  response->position = closure_percent();
  response->voltage = static_cast<double>(24.0);
  response->current =
      commanded_current_limit_ma_ < 250 ? 250 : commanded_current_limit_ma_;
  response->velocity = get_velocity_percent();
}

std::pair<double, double> JointStateSimulator::evaluate_joint(
    const std::string& name,
    const std::map<std::string, double>& root_positions,
    const std::map<std::string, double>& root_velocities,
    std::map<std::string, std::pair<double, double>>& cache) const {
  const auto cached = cache.find(name);
  if (cached != cache.end()) {
    return cached->second;
  }

  const JointInfo& joint = joints_.at(name);
  std::pair<double, double> state;
  if (!joint.has_mimic) {
    state = {root_positions.at(name), root_velocities.at(name)};
  } else {
    const std::pair<double, double> parent = evaluate_joint(
        joint.mimic_parent, root_positions, root_velocities, cache);
    state = {joint.multiplier * parent.first + joint.offset,
             joint.multiplier * parent.second};
  }
  cache[name] = state;
  return state;
}

void JointStateSimulator::publish_state() {
  const std::chrono::steady_clock::time_point now_steady =
      std::chrono::steady_clock::now();
  std::map<std::string, double> root_positions = positions_;
  std::map<std::string, double> root_velocities;
  for (const auto& item : roots_) {
    root_velocities[item.first] = 0.0;
  }

  for (auto iter = motions_.begin(); iter != motions_.end();) {
    const std::string& name = iter->first;
    const Motion& motion = iter->second;
    const double delta = motion.target - motion.start;
    const double duration = motion.duration;

    if (duration <= 0.0) {
      root_positions[name] = motion.target;
      iter = motions_.erase(iter);
      continue;
    }

    const double elapsed =
        std::chrono::duration<double>(now_steady - motion.start_time).count();
    const double t = std::clamp(elapsed / duration, 0.0, 1.0);
    const double smooth = t * t * (3.0 - 2.0 * t);
    root_positions[name] = motion.start + delta * smooth;
    root_velocities[name] = delta * (6.0 * t * (1.0 - t)) / duration;
    if (t >= 1.0) {
      root_positions[name] = motion.target;
      root_velocities[name] = 0.0;
      iter = motions_.erase(iter);
    } else {
      ++iter;
    }
  }

  for (const auto& item : root_positions) {
    positions_[item.first] = item.second;
  }

  std::map<std::string, std::pair<double, double>> joint_states;
  for (const auto& name : joint_order_) {
    (void)evaluate_joint(name, root_positions, root_velocities, joint_states);
  }

  sensor_msgs::msg::JointState message;
  message.header.stamp = now();
  message.name = joint_order_;
  message.position.reserve(joint_order_.size());
  message.velocity.reserve(joint_order_.size());
  for (const auto& name : joint_order_) {
    message.position.push_back(joint_states.at(name).first);
    message.velocity.push_back(joint_states.at(name).second);
  }
  if (publisher_) {
    publisher_->publish(message);
  }

  if (command_publisher_) {
    std_msgs::msg::Float64MultiArray command;
    command.data.reserve(effort_joint_order_.size());
    const double current_scale =
        static_cast<double>(commanded_current_limit_ma_) / 400.0;
    const double ramp_elapsed =
        std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                      effort_ramp_start_)
            .count();
    const double effort_ramp =
        effort_enabled_
            ? std::clamp(ramp_elapsed / effort_ramp_duration_, 0.0, 1.0)
            : 0.0;
    const double effort_limit =
        max_finger_effort_ * current_scale * effort_ramp;
    for (const auto& name : effort_joint_order_) {
      const auto measured = measured_positions_.find(name);
      if (measured == measured_positions_.end()) {
        command.data.push_back(0.0);
        continue;
      }
      const auto measured_velocity = measured_velocities_.find(name);
      const double velocity = measured_velocity == measured_velocities_.end()
                                  ? 0.0
                                  : measured_velocity->second;
      const double error = joint_states.at(name).first - measured->second;
      const double effort =
          std::clamp(finger_stiffness_ * error - finger_damping_ * velocity,
                     -effort_limit, effort_limit);
      command.data.push_back(effort);
    }
    command_publisher_->publish(command);
  }

  if (position_command_publisher_) {
    std_msgs::msg::Float64MultiArray command;
    command.data.reserve(position_joint_order_.size());
    for (const auto& name : position_joint_order_) {
      command.data.push_back(joint_states.at(name).first);
    }
    position_command_publisher_->publish(command);
  }
}

}  // namespace qbhand_simulation
