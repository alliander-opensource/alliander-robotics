// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "lld/LLDQBSoftHandSimulation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <utility>

#include "interfaces/IQBSoftHandIndustry.hpp"

LLDQBSoftHandSimulation::LLDQBSoftHandSimulation(
    rclcpp::Node::SharedPtr node, std::function<void(HandState)> state_callback)
    : IQBSoftHandIndustry(),
      is_queueing_(false),
      running_(true),
      node_(std::move(node)),
      state_callback_(std::move(state_callback)) {
  set_closure_client_ =
      node_->create_client<qbhand_interfaces::srv::SetClosure>(
          "qbhand_sim/set_closure");
  if (!set_closure_client_->wait_for_service(std::chrono::seconds(10))) {
    throw std::runtime_error("Simulation service 'set_closure' not available");
  }
  get_statistics_client_ =
      node_->create_client<qbhand_interfaces::srv::GetStatistics>(
          "qbhand_sim/get_statistics");
  queue_thread_ = std::thread([this]() {
    while (running_) {
      if (is_queueing_ && !command_queue_.empty()) {
        std::string command = command_queue_.front();
        command_queue_.pop();
        wait_for_target_reached(
            0.5, 10.0);  // Wait for the hand to reach the target position
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
    }
  });
}

LLDQBSoftHandSimulation::~LLDQBSoftHandSimulation() {
  running_ = false;
  if (queue_thread_.joinable()) {
    queue_thread_.join();
  }
}

int8_t LLDQBSoftHandSimulation::set_closure(const double position,
                                            const double velocity,
                                            const double current) {
  if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
      velocity > 100.0 || current < 62.5 || current > 100.0) {
    return -1;  // Out of range
  }

  auto request =
      std::make_shared<qbhand_interfaces::srv::SetClosure::Request>();
  request->position = position;
  request->speed = velocity;
  const double ma = 250.0 + (current - 62.5) / 37.5 * 150.0;
  request->max_current_ma = static_cast<uint32_t>(std::lround(ma));

  state_callback_(HandState::MOVING);

  auto future = set_closure_client_->async_send_request(request);

  if (future.wait_for(std::chrono::seconds(5)) != std::future_status::ready) {
    state_callback_(HandState::IDLE);
    return -2;
  }

  auto response = future.get();

  if (!response->accepted) {
    RCLCPP_ERROR(node_->get_logger(), "set_closure rejected: %s",
                 response->message.c_str());
  }

  state_callback_(HandState::IDLE);
  return response->accepted ? 0 : -3;
}

bool LLDQBSoftHandSimulation::is_initialized() { return true; }

int8_t LLDQBSoftHandSimulation::set_queueing(const bool queue) {
  command_queue_ = {};
  is_queueing_ = queue;
  return 0;
}

double LLDQBSoftHandSimulation::get_current() {
  double current = 0.0;
  auto request =
      std::make_shared<qbhand_interfaces::srv::GetStatistics::Request>();

  auto future = get_statistics_client_->async_send_request(request);

  if (future.wait_for(timeout) == std::future_status::ready) {
    auto response = future.get();
    current = response->current;
    std::cout << "Current = " << current << std::endl;
  }
  return current;
}

double LLDQBSoftHandSimulation::get_voltage() {
  double voltage = 0.0;
  auto request =
      std::make_shared<qbhand_interfaces::srv::GetStatistics::Request>();

  auto future = get_statistics_client_->async_send_request(request);

  if (future.wait_for(timeout) == std::future_status::ready) {
    auto response = future.get();
    voltage = response->voltage;
    std::cout << "Voltage = " << voltage << std::endl;
  }
  return voltage;
}

double LLDQBSoftHandSimulation::get_position() {
  double position = 0.0;
  auto request =
      std::make_shared<qbhand_interfaces::srv::GetStatistics::Request>();

  auto future = get_statistics_client_->async_send_request(request);

  if (future.wait_for(timeout) == std::future_status::ready) {
    auto response = future.get();
    position = response->position;
    std::cout << "Position = " << position << std::endl;
  }
  return position;
}

double LLDQBSoftHandSimulation::get_velocity() {
  double velocity = 0.0;
  auto request =
      std::make_shared<qbhand_interfaces::srv::GetStatistics::Request>();

  auto future = get_statistics_client_->async_send_request(request);

  if (future.wait_for(timeout) == std::future_status::ready) {
    auto response = future.get();
    velocity = response->velocity;
    std::cout << "Velocity = " << velocity << std::endl;
  }
  return velocity;
}

int8_t LLDQBSoftHandSimulation::wait_for_target_reached(
    const double threshold, const double timeout_sec) {
  std::this_thread::sleep_for(std::chrono::milliseconds(
      200));  // Allow some time for the command to be processed
  const auto start_time = std::chrono::steady_clock::now();
  const std::chrono::duration<double> timeout_duration =
      std::chrono::duration<double>(timeout_sec);

  double prev_pos = get_position();

  while (true) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    const double curr_pos = get_position();
    if (std::abs(curr_pos - prev_pos) < threshold) {
      return 0;  // Target reached
    }
    prev_pos = curr_pos;

    if (std::chrono::steady_clock::now() - start_time >= timeout_duration) {
      return -1;  // Timeout
    }
  }
}

void LLDQBSoftHandSimulation::stop() {
  const double current_position = get_position();
  command_queue_ = {};
  set_closure(current_position, 100, 100);
  state_callback_(HandState::EMERGENCY_STOP);
}

bool LLDQBSoftHandSimulation::is_moving() {
  const double cur_pos = get_position();
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  const double new_pos = get_position();
  return cur_pos != new_pos;
}

int32_t LLDQBSoftHandSimulation::map(int32_t value, const int32_t fromLow,
                                     const int32_t fromHigh,
                                     const int32_t toLow,
                                     const int32_t toHigh) {
  value = (value - fromLow) * (toHigh - toLow) / (fromHigh - fromLow) + toLow;
  return value;
}
