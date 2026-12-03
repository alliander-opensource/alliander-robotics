// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

class IQBSoftHandIndustry
{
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
                                           double timeout_sec = 10.0) = 0;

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
