// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "lld/LLDQBSoftHand.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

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

int8_t LLDQBSoftHand::set_closure(const double position, const double velocity,
                                  const double current)
{
    if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
        velocity > 100.0 || current < 62.5 || current > 100.0)
    {
        return -1; // Out of range
    }

    if (robot_hand_.getWaitForStableGrasp())
    {
        command_queue_.emplace(position, velocity, current);
    }
    else
    {
        return send_move_command(position, velocity, current);
    }

    return 0; // Success
}

int8_t LLDQBSoftHand::send_move_command(const double position,
                                        const double velocity,
                                        const double current)
{
    if (position < 0.0 || position > 100.0 || velocity < 12.5 ||
        velocity > 100.0 || current < 62.5 || current > 100.0)
    {
        return -1; // Out of range
    }

    return static_cast<int8_t>(robot_hand_.setClosure(
        static_cast<float>(position), static_cast<float>(velocity),
        static_cast<float>(current)));
}

bool LLDQBSoftHand::is_initialized() { return robot_hand_.isInitialized(); }

double LLDQBSoftHand::get_current() { return robot_hand_.getCurrent(); }

double LLDQBSoftHand::get_voltage() { return robot_hand_.getVoltage(); }

double LLDQBSoftHand::get_position() { return robot_hand_.getPosition(); }

double LLDQBSoftHand::get_velocity() { return robot_hand_.getVelocity(); }

void LLDQBSoftHand::stop()
{
    double current_position = get_position();
    send_move_command(current_position, 12.5, 62.5);
}

int8_t LLDQBSoftHand::wait_for_target_reached(const double /*threshold*/,
                                              const double /*timeout_sec*/)
{
    return static_cast<int8_t>(robot_hand_.waitForTargetReached());
}

int8_t LLDQBSoftHand::set_queueing(const bool queue)
{
    command_queue_ = {};
    return static_cast<int8_t>(robot_hand_.setWaitForStableGrasp(queue));
}

bool LLDQBSoftHand::is_moving()
{
    double cur_pos = get_position();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    double new_pos = get_position();
    return cur_pos != new_pos;
}

bool LLDQBSoftHand::is_holding_something()
{
    const double pos = get_position();
    if (pos < 30)
    {
        return false; // If the hand is not closed enough, it cannot be holding
        // anything
    }

    constexpr double MIN_CUR_FOR_HOLDING = 105.0;
    if (get_current() > MIN_CUR_FOR_HOLDING)
    {
        return true;
    }

    return false;
}
