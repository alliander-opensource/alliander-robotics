// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <thread>

#include "lld/LLDQBSoftHandSimulation.hpp"
#include "tests/test_package.hpp"

using namespace std::chrono_literals;

using GetStatistics = qbhand_interfaces::srv::GetStatistics;
using SetClosure = qbhand_interfaces::srv::SetClosure;

namespace
{
    class RosEnvironment : public ::testing::Environment
    {
    public:
        void SetUp() override { rclcpp::init(0, nullptr); }

        void TearDown() override { rclcpp::shutdown(); }
    };

    const ::testing::Environment* const kRosEnv =
        ::testing::AddGlobalTestEnvironment(new RosEnvironment);

    /**
 * Stand-in for the real qbhand_joint_state_simulator. It offers the same two
 * services with the same names and lets a test decide how it responds.
 */
    class FakeSimulator : public rclcpp::Node
    {
    public:
        FakeSimulator() : Node("fake_qbhand_sim")
        {
            set_closure_srv_ = create_service<SetClosure>(
                "/qbhand_sim/set_closure",
                [this](const std::shared_ptr<SetClosure::Request> request,
                       std::shared_ptr<SetClosure::Response> response)
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    last_request_ = *request;
                    ++set_closure_calls_;
                    response->accepted = accept_;
                    response->message = accept_ ? "accepted" : "rejected by fake";
                    if (accept_)
                    {
                        response->accepted_position = request->position;
                        position_ = request->position;
                    }
                });

            get_statistics_srv_ = create_service<GetStatistics>(
                "/qbhand_sim/get_statistics",
                [this](const std::shared_ptr<GetStatistics::Request>,
                       std::shared_ptr<GetStatistics::Response> response)
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    if (drifting_)
                    {
                        position_ += 5.0;
                    }
                    response->position = position_;
                    response->voltage = voltage_;
                    response->current = current_;
                    response->velocity = velocity_;
                });
        }

        void set_statistics(const double position, const double voltage,
                            const double current, const double velocity)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            position_ = position;
            voltage_ = voltage;
            current_ = current;
            velocity_ = velocity;
        }

        int set_closure_calls()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return set_closure_calls_;
        }

        SetClosure::Request last_request()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return last_request_;
        }

    private:
        rclcpp::Service<SetClosure>::SharedPtr set_closure_srv_;
        rclcpp::Service<GetStatistics>::SharedPtr get_statistics_srv_;

        std::mutex mutex_;
        bool accept_{true};
        bool drifting_{false};
        int set_closure_calls_{0};
        SetClosure::Request last_request_;
        double position_{0.0};
        double voltage_{24.0};
        double current_{250.0};
        double velocity_{0.0};
    };
} // namespace

class LLDQBSoftHandSimulationTest : public testing::Test
{
public:
protected:
    void SetUp() override
    {
        sim_node_ = std::make_shared<FakeSimulator>();
        lld_node_ = std::make_shared<rclcpp::Node>("lld_node_test");
        executor_.add_node(sim_node_);
        executor_.add_node(lld_node_);
        spin_thread_ = std::thread([this]() { executor_.spin(); });

        lld_ = std::make_unique<LLDQBSoftHandSimulation>(
            lld_node_, [this](HandState state)
            {
                std::lock_guard<std::mutex> lock(states_mutex_);
                states_.push_back(state);
            });
    }

    void TearDown() override
    {
        executor_.remove_node(sim_node_);
        executor_.remove_node(lld_node_);
        sim_node_.reset();
        lld_node_.reset();
        executor_.cancel();
        if (spin_thread_.joinable())
        {
            spin_thread_.join();
        }
    }

    std::vector<HandState> states()
    {
        std::lock_guard<std::mutex> lock(states_mutex_);
        return states_;
    }

    std::shared_ptr<FakeSimulator> sim_node_;
    std::shared_ptr<rclcpp::Node> lld_node_;
    std::thread spin_thread_;
    rclcpp::executors::MultiThreadedExecutor executor_;
    std::unique_ptr<LLDQBSoftHandSimulation> lld_;

    std::mutex states_mutex_;
    std::vector<HandState> states_;
};

/**
 * @brief Construct a new test f object
 *
 */
TEST_F(LLDQBSoftHandSimulationTest, IsInitializedReturnsTrue)
{
    EXPECT_TRUE(lld_->is_initialized());
}

/**
 * @brief Construct a new test f object
 *
 */
TEST_F(LLDQBSoftHandSimulationTest, SetClosureSuccessSendsValuesToSimulator)
{
    EXPECT_EQ(lld_->set_closure(50.0, 40.0, 80.0), 0);

    ASSERT_EQ(sim_node_->set_closure_calls(), 1);
    const SetClosure::Request request = sim_node_->last_request();
    EXPECT_DOUBLE_EQ(request.position, 50.0);
    EXPECT_DOUBLE_EQ(request.speed, 40.0);
    EXPECT_EQ(request.max_current_ma, 320u);
}

/**
 * @brief Construct a new test f object
 *
 */
TEST_F(LLDQBSoftHandSimulationTest, GetVoltageSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

    EXPECT_DOUBLE_EQ(lld_->get_voltage(), 24.0);
}

/**
 * @brief Construct a new test f object
 *
 */
TEST_F(LLDQBSoftHandSimulationTest, GetCurrentSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

    EXPECT_DOUBLE_EQ(lld_->get_current(), 320.0);
}

/**
 * @brief Construct a new test f object
 *
 */
TEST_F(LLDQBSoftHandSimulationTest, GetClosureSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

    EXPECT_DOUBLE_EQ(lld_->get_velocity(), 12.5);
}
