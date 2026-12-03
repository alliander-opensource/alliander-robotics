// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "lld/LLDQBSoftHand.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

/**
 * @brief Construct the low-level qb SoftHand controller.
 * @param device_ip IPv4 address of the qb SoftHand device.
 * @throws std::runtime_error If EtherCAT mode or the right-hand
 * configuration cannot be set.
 */
LLDQBSoftHand::LLDQBSoftHand(const std::string& device_ip)
    : IQBSoftHandIndustry(), robot_hand_(device_ip, 2)
{
    if (robot_hand_.setEthercatConnection(true) !=
        0)
    {
        // true for Ethercat, false for Ethernet
    throw std::runtime_error("Failed to set Ethercat connection mode.");
  }

    if (robot_hand_.setHandSide(true) !=
        0)
    {
        // true for Right-Hand, false for Left-Hand
        throw std::runtime_error("Failed to set hand side to right.");
    }

    queue_thread_ = std::thread([this]()
    {
        while (robot_hand_.getWaitForStableGrasp())
        {
            if (!command_queue_.empty())
            {
                std::cout << robot_hand_.getStatisticsFull() << std::endl;
                auto [position, velocity, current] = command_queue_.front();
                command_queue_.pop();
                send_move_command(position, velocity, current);
                if (robot_hand_.waitForTargetReached() != 0)
                {
          throw std::runtime_error("Failed to wait for target reached.");
        }
      }
    }
  });
  queue_thread_.detach();
}

/**
 * @brief Queue or immediately send a closure command.
 * @param position Closure position in percent, in the range [0, 100].
 * @param velocity Closure velocity in percent, in the range [12.5, 100].
 * @param current Maximum motor current in percent, in the range [62.5, 100].
 * @return int8_t 0 on success, or -1 if a command value is out of range.
 */
int8_t LLDQBSoftHand::set_closure(const double position, const double velocity,
                                  const double current)
{
    if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
        velocity > 100.0 || current < 62.5 || current > 100.0)
    {
    return -1;  // Out of range
  }

  if (robot_hand_.getWaitForStableGrasp())
    {
        command_queue_.emplace(position, velocity, current);
    }
    else
    {
    return send_move_command(position, velocity, current);
  }

  return 0;  // Success
}

/**
 * @brief Send a closure command directly to the device API.
 * @param position Closure position in percent, in the range [0, 100].
 * @param velocity Closure velocity in percent, in the range [12.5, 100].
 * @param current Maximum motor current in percent, in the range [62.5, 100].
 * @return int8_t 0 on success, -1 for an out-of-range value, or the
 * communication status returned by the device API.
 */
int8_t LLDQBSoftHand::send_move_command(const double position,
                                        const double velocity,
                                        const double current)
{
    if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
        velocity > 100.0 || current < 62.5 || current > 100.0)
    {
    return -1;  // Out of range
  }

  return static_cast<int8_t>(robot_hand_.setClosure(
      static_cast<float>(position), static_cast<float>(velocity),
      static_cast<float>(current)));
}

/**
 * @brief Check whether the underlying Industry API initialized successfully.
 * @return bool True if initialization succeeded, false otherwise.
 */
bool LLDQBSoftHand::is_initialized() { return robot_hand_.isInitialized(); }

/**
 * @brief Get the current motor torque in percent of the maximum value.
 * @return double Motor torque percentage.
 */
double LLDQBSoftHand::get_current() { return robot_hand_.getCurrent(); }

/**
 * @brief Get the Elmo driver input voltage.
 * @return double Input voltage in volts.
 */
double LLDQBSoftHand::get_voltage() { return robot_hand_.getVoltage(); }

/**
 * @brief Get the current motor position in percent.
 * @return double Motor position percentage.
 */
double LLDQBSoftHand::get_position() { return robot_hand_.getPosition(); }

/**
 * @brief Get the current motor velocity in percent.
 * @return double Motor velocity percentage.
 */
double LLDQBSoftHand::get_velocity() { return robot_hand_.getVelocity(); }

/**
 * @brief Stop the hand by moving it to the current position at minimum
 * velocity and current.
 */
void LLDQBSoftHand::stop() {
  double current_position = get_position();
  send_move_command(current_position, 12.5, 62.5);
}

/**
 * @brief Wait for the device to report that the target position is reached.
 * @param threshold Unused position-change threshold.
 * @param timeout_sec Unused maximum wait duration in seconds.
 * @return int8_t 0 on success, or -3 if communication is lost.
 */
int8_t LLDQBSoftHand::wait_for_target_reached(const double /*threshold*/,
                                              const double /*timeout_sec*/)
{
    return static_cast<int8_t>(robot_hand_.waitForTargetReached());
}

/**
 * @brief Configure stable-grasp queueing and clear pending commands.
 * @param queue True to enable queueing, false to disable it.
 * @return int8_t 0 on success, or the communication status returned by the
 * device API.
 */
int8_t LLDQBSoftHand::set_queueing(const bool queue) {
  command_queue_ = {};
  return static_cast<int8_t>(robot_hand_.setWaitForStableGrasp(queue));
}

/**
 * @brief Estimate whether the hand is moving from two position samples.
 * @return bool True if the position changed during the 100 ms sampling
 * interval, false otherwise.
 */
bool LLDQBSoftHand::is_moving() {
  double cur_pos = get_position();
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  double new_pos = get_position();
  return cur_pos != new_pos;
}

/**
 * @brief Estimate whether the hand is holding an object.
 * @return bool True if the hand is sufficiently closed and its motor current
 * exceeds the holding threshold, false otherwise.
 */
bool LLDQBSoftHand::is_holding_something() {
  const double pos = get_position();
  if (pos < 30) {
    return false;  // If the hand is not closed enough, it cannot be holding
    // anything
  }

  constexpr double MIN_CUR_FOR_HOLDING = 105.0;
  if (get_current() > MIN_CUR_FOR_HOLDING)
    {
        return true;
    }

  return false;
}
