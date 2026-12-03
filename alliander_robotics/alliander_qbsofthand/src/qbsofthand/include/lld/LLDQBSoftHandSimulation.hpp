// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once
#include <queue>
#include <thread>

#include "../HandStateMachine.hpp"
#include "../interfaces/IQBSoftHandIndustry.hpp"
#include "qbhand_interfaces/srv/get_statistics.hpp"
#include "qbhand_interfaces/srv/set_closure.hpp"
#include "rclcpp/rclcpp.hpp"

static constexpr std::chrono::seconds timeout{2};

class LLDQBSoftHandSimulation : public IQBSoftHandIndustry
{
public:
    /**
   * @brief Construct a new LLDQBSoftHandSimulation object.
   *
   * @throws std::runtime_error if the serial port fails to open.
   * @param state_callback a callback function that will be called whenever the
   * hand state changes
   */
    LLDQBSoftHandSimulation(rclcpp::Node::SharedPtr node,
                            std::function<void(HandState)> state_callback);

    /**
   * @brief Destroy the LLDQBSoftHandSimulation object
   */
    ~LLDQBSoftHandSimulation() override;

    /**
   * @brief Deleted copy constructor to prevent copying
   */
    LLDQBSoftHandSimulation(const LLDQBSoftHandSimulation&) = delete;

    /**
   * @brief Deleted copy assignment operator to prevent copying
   */
    LLDQBSoftHandSimulation& operator=(const LLDQBSoftHandSimulation&) = delete;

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

    /**
   * @brief Stop the qb SoftHand Industry, by moving to the current position
   * with minimum velocity and current.
   */
    void stop() override;

    /**
   * @brief Check if the qb SoftHand Industry is currently moving.
   *
   * @return true if the hand is moving, false otherwise.
   */
    bool is_moving() override;

    /**
   * @brief Map a value linearly between two ranges.
   */
    static int32_t map(int32_t value, int32_t fromLow, int32_t fromHigh,
                       int32_t toLow, int32_t toHigh);

private:
    /**
   * @brief Send a query command to the serial device and parse the numeric
   * response, skipping non-numeric tokens/echoes.
   *
   * @param command The query command string (e.g. "PU;\n\r")
   * @return double The parsed response value or 0.0 on failure.
   */
    double query_double(const std::string& command);

    std::queue<std::string> command_queue_;
    std::thread queue_thread_;
    bool is_queueing_;
    bool running_;

    rclcpp::Node::SharedPtr node_;
    std::function<void(HandState)> state_callback_;

    rclcpp::Client<qbhand_interfaces::srv::SetClosure>::SharedPtr
    set_closure_client_;
    rclcpp::Client<qbhand_interfaces::srv::GetStatistics>::SharedPtr
    get_statistics_client_;
};
