// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <chrono>
#include <cmath>
#include <thread>
#pragma once

/**
 * @brief Interface for controlling and monitoring a qb SoftHand Industry.
 *
 * This abstract interface defines the common low-level operations used by
 * hardware and simulation implementations. It provides commands for closure
 * control, queueing, stopping, and target waiting, as well as measurements of
 * position, velocity, current, and voltage.
 *
 * Concrete implementations are responsible for communicating with the hand and
 * converting the percent-based command values used by this interface to their
 * device-specific protocol. Instances are not copyable.
 */
class IQBSoftHandIndustry {
 public:
  /**
   * @brief Construct a new IQBSoftHandIndustry object
   */
  IQBSoftHandIndustry() = default;

  /**
   * @brief Destroy the IQBSoftHandIndustry object
   */
  virtual ~IQBSoftHandIndustry() = default;

  /**
   * @brief Deleted copy constructor to prevent copying
   */
  IQBSoftHandIndustry(const IQBSoftHandIndustry&) = delete;

  /**
   * @brief Deleted copy assignment operator to prevent copying
   */
  IQBSoftHandIndustry& operator=(const IQBSoftHandIndustry&) = delete;

  /**
   * @brief Set the closure of the qb SoftHand Industry
   *
   * @param position The percent-position command reference, in range [0, 100]%
   * where 0 is the fully open configuration, and 100 is the fully closed.
   * @param velocity The speed command reference, in range [12.5, 100]%
   * where 12.5 is the minimum velocity of the closure, and 100 is full speed.
   * @param current The current threshold for the motor, in range [62.5, 100]%
   * where 62.5 is the minimum force that the hand can apply, and 100 is the
   * maximum.
   * @return int8_t Returns 0 on success; -1 if at least one of the percent
   * values is out of range; -3 if communication is lost.
   */
  virtual int8_t set_closure(double position, double velocity,
                             double current) = 0;

  /**
   * @brief check if the qb SoftHand Industry API is initialized
   *
   * @return true if initialized, false otherwise
   */
  virtual bool is_initialized() = 0;

  /**
   * @brief Set the queueing mode of the qb SoftHand Industry
   *
   * @param queue true to enable queueing, false to disable
   * @return int8_t Returns 0 on success
   */
  virtual int8_t set_queueing(bool queue) = 0;

  /**
   * @brief Get the current of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor torque in percent
   * value w.r.t. the maximum value.
   */
  virtual double get_current() = 0;

  /**
   * @brief Get the voltage of the qb SoftHand Industry
   *
   * @return double The Elmo input Voltage [V].
   */
  virtual double get_voltage() = 0;

  /**
   * @brief Get the position of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor position in percent
   * value w.r.t. the maximum value.
   */
  virtual double get_position() = 0;

  /**
   * @brief Get the velocity of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor velocity in percent
   * value w.r.t. the maximum value.
   */
  virtual double get_velocity() = 0;

  /**
   * @brief Stop the qb SoftHand Industry, by moving to the current position
   * with minimum velocity and current.
   */
  virtual void stop() = 0;

  /**
   * @brief Wait until the qb SoftHand Industry has reached the commanded
   * position.
   *
   * @param threshold The position change threshold below which motion is
   * considered complete.
   * @param timeout_sec The maximum polling timeout in seconds.
   * @return int8_t Returns 0 on success; non-zero if timeout or error occurs.
   */
  virtual int8_t wait_for_target_reached(double threshold = 0.1,
                                         double timeout_sec = 10.0) {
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
  };

  /**
   * @brief Check if the qb SoftHand Industry is currently moving.
   *
   * @return true if the hand is moving, false otherwise.
   */
  virtual bool is_moving() = 0;

  /**
   * @brief Estimate whether the hand is holding an object.
   * @return true if the hand is holding something, false otherwise.
   */
  virtual bool is_holding_something() { return false; }
};
