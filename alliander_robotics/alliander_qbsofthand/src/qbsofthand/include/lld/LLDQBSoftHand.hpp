// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once
#include <qbsofthand_industry_api.h>

#include <queue>
#include <thread>

#include "../interfaces/IQBSoftHandIndustry.hpp"

/**
 * @brief Low-level qb SoftHand implementation that communicates over EtherCAT.
 *
 * This class converts closure commands to qb SoftHand Industry API commands,
 * optionally queues commands, queries hand measurements, and reports state
 * changes through a callback.
 */
class LLDQBSoftHand : public IQBSoftHandIndustry {
 public:
  /**
   * @brief Construct a new LLDQBSoftHand object
   * @throws std::runtime_error if the qb SoftHand Industry API fails to
   * initialize or set Ethercat connection mode or hand side.
   * @param device_ip The IPv4 address used for the UDP socket connection. It
   * must be a valid IPv4 address.
   */
  LLDQBSoftHand(const std::string& device_ip = "192.168.1.110"); //NOSONAR

  /**
   * @brief Destroy the LLDQBSoftHand object
   */
  ~LLDQBSoftHand() override = default;

  /**
   * @brief Deleted copy constructor to prevent copying
   */
  LLDQBSoftHand(const LLDQBSoftHand&) = delete;

  /**
   * @brief Deleted copy assignment operator to prevent copying
   */
  LLDQBSoftHand& operator=(const LLDQBSoftHand&) = delete;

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
  int8_t set_closure(double position, double velocity, double current) override;

  /**
   * @brief check if the qb SoftHand Industry API is initialized
   *
   * @return true if initialized, false otherwise
   */
  bool is_initialized() override;

  /**
   * @brief Set the queueing mode of the qb SoftHand Industry
   *
   * @param queue true to enable queueing, false to disable
   * @return int8_t Returns 0 on success
   */
  int8_t set_queueing(bool queue) override;

  /**
   * @brief Get the current of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor torque in percent
   * value w.r.t. the maximum value.
   */
  bool is_moving() override;

  /**
   * @brief Estimate whether the hand is holding an object.
   * @return true if the hand is holding something, false otherwise.
   */
  bool is_holding_something() override;

  /**
   * @brief Get the current of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor torque in percent
   * value w.r.t. the maximum value.
   */
  double get_current() override;

  /**
   * @brief Get the voltage of the qb SoftHand Industry
   *
   * @return double The Elmo input Voltage [V].
   */
  double get_voltage() override;

  /**
   * @brief Get the position of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor position in percent
   * value w.r.t. the maximum value.
   */
  double get_position() override;

  /**
   * @brief Get the velocity of the qb SoftHand Industry
   *
   * @return double The actual qb SoftHand Industry motor velocity in percent
   * value w.r.t. the maximum value.
   */
  double get_velocity() override;

  /**
   * @brief Stop the qb SoftHand Industry, by moving to the current position
   * with minimum velocity and current.
   */
  void stop() override;

  /**
   * @brief Wait until the qb SoftHand Industry has reached the commanded
   * position.
   *
   * @param threshold The position change threshold below which motion is
   * considered complete.
   * @param timeout_sec The maximum polling timeout in seconds.
   * @return int8_t Returns 0 on success; non-zero if timeout occurs.
   */
  int8_t wait_for_target_reached(double threshold = 0.1,
                                 double timeout_sec = 10.0) override;

 private:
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
  int8_t send_move_command(double position, double velocity, double current);

  /** @brief Queued closure commands containing position, velocity, and
   * current.*/
  std::queue<std::tuple<double, double, double>> command_queue_;
  /** @brief Worker thread that sends queued commands while stable-grasp waiting
   * is enabled. */
  std::thread queue_thread_;
  /** @brief Underlying UDP or serial qb SoftHand Industry API instance. */
  qbsofthand_industry_api::qbSoftHandIndustryAPI robot_hand_;
};
