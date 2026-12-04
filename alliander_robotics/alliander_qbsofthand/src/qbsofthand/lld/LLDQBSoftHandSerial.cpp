// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "lld/LLDQBSoftHandSerial.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "interfaces/IQBSoftHandIndustry.hpp"

LLDQBSoftHandSerial::LLDQBSoftHandSerial(
    const std::string& device_adres, const uint32_t baud_rate,
    std::function<void(HandState)> state_callback)
    : IQBSoftHandIndustry(),
      serial_(device_adres, baud_rate),
      is_queueing_(false),
      running_(true),
      state_callback_(std::move(state_callback)) {
  queue_thread_ = std::thread([this]() {
    while (running_) {
      if (is_queueing_ && !command_queue_.empty()) {
        std::string command = command_queue_.front();
        command_queue_.pop();
        send_move_command(command);
        wait_for_target_reached(
            0.5, 10.0);  // Wait for the hand to reach the target position
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
    }
  });
}

LLDQBSoftHandSerial::~LLDQBSoftHandSerial() {
  running_ = false;
  if (queue_thread_.joinable()) {
    queue_thread_.join();
  }
}

int8_t LLDQBSoftHandSerial::set_closure(const double position,
                                        const double velocity,
                                        const double current) {
  if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
      velocity > 100.0 || current < 62.5 || current > 100.0) {
    return -1;  // Out of range
  }

  std::string command =
      "UI[1]=" +
      std::to_string(
          map(static_cast<signed short>(position * 38), 0, 3800, 0, 3800)) +
      ";\n\r" + "UI[2]=" +
      std::to_string(
          map(static_cast<signed short>(velocity * 32), 400, 3200, 400, 3200)) +
      ";\n\r"
      "UI[3]=" +
      std::to_string(
          map(static_cast<signed short>(current * 4.5), 250, 450, 250, 450)) +
      ";\n\r";

  if (is_queueing_) {
    command_queue_.emplace(command);
  } else {
    return send_move_command(command);
  }

  return 0;  // Success
}

bool LLDQBSoftHandSerial::is_initialized() { return true; }

int8_t LLDQBSoftHandSerial::set_queueing(const bool queue) {
  command_queue_ = {};
  is_queueing_ = queue;
  return 0;
}

double LLDQBSoftHandSerial::query_double(const std::string& command) {
  serial_.write(command);
  serial_.read();
  for (int retry = 0; retry < 5; ++retry) {
    std::string response = serial_.read();
    if (response.empty()) {
      continue;
    }
    try {
      size_t idx = 0;
      double val = std::stod(response, &idx);
      if (idx > 0) {
        return val;
      }
    } catch (const std::exception&) {
      // Ignored non-numeric responses (e.g. echo of command "PU", "UI[1]=...",
      // etc.)
    }
  }
  return 0.0;
}

double LLDQBSoftHandSerial::get_current() {
  const double iq = query_double("IQ;\n\r");
  return iq * 250.0;
}

double LLDQBSoftHandSerial::get_voltage() { return query_double("AN[6];\n\r"); }

double LLDQBSoftHandSerial::get_position() {
  const double pu = query_double("PU;\n\r");
  const double clamped_pu = std::clamp(pu, -4096.0, 4096.0);
  return (clamped_pu / 3800.0) * 100.0;
}

double LLDQBSoftHandSerial::get_velocity() {
  const double vu = query_double("VU;\n\r");
  return (vu / 3200.0) * 100.0;
}

int8_t LLDQBSoftHandSerial::wait_for_target_reached(const double threshold,
                                                    const double timeout_sec) {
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

int8_t LLDQBSoftHandSerial::send_move_command(const std::string& command) {
  state_callback_(HandState::MOVING);
  serial_.write(command);
  serial_.read();  // Read the response to clear the buffer
  serial_.read();  // Read the response to clear the buffer
  serial_.read();  // Read the response to clear the buffer
  state_callback_(HandState::IDLE);
  return 0;  // Success
}

void LLDQBSoftHandSerial::stop() {
  const double current_position = get_position();
  command_queue_ = {};
  send_move_command(
      "UI[1]=" +
      std::to_string(map(static_cast<signed short>(current_position * 38), 0,
                         3800, 0, 3800)) +
      ";\n\r" + "UI[2]=" +
      std::to_string(
          map(static_cast<signed short>(12.5 * 32), 400, 3200, 400, 3200)) +
      ";\n\r"
      "UI[3]=" +
      std::to_string(
          map(static_cast<signed short>(62.5 * 4.5), 250, 450, 250, 450)) +
      ";\n\r");
}

bool LLDQBSoftHandSerial::is_moving() {
  const double cur_pos = get_position();
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  const double new_pos = get_position();
  return cur_pos != new_pos;
}

bool LLDQBSoftHandSerial::is_holding_something() {
  const double pos = get_position();
  if (pos < 30) {
    return false;  // If the hand is not closed enough, it cannot be holding
                   // anything
  }

  constexpr double MIN_CUR_FOR_HOLDING = 105.0;
  if (get_current() > MIN_CUR_FOR_HOLDING) {
    return true;
  }

  return false;
}

int32_t LLDQBSoftHandSerial::map(int32_t value, const int32_t fromLow,
                                 const int32_t fromHigh, const int32_t toLow,
                                 const int32_t toHigh) {
  value = (value - fromLow) * (toHigh - toLow) / (fromHigh - fromLow) + toLow;
  return value;
}
