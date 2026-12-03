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

namespace {

/**
 * @brief Initializes and shuts down the process-wide ROS 2 environment.
 */
class RosEnvironment : public ::testing::Environment {
 public:
  /** @brief Initialize the ROS 2 client library for the test suite. */
  void SetUp() override { rclcpp::init(0, nullptr); }

  /** @brief Shut down the ROS 2 client library after the test suite. */
  void TearDown() override { rclcpp::shutdown(); }
};

/** @brief Global ROS 2 environment registered for this test binary. */
const ::testing::Environment* const kRosEnv =
    ::testing::AddGlobalTestEnvironment(new RosEnvironment);

/**
 * @brief Stand-in ROS 2 node for the real qbhand joint-state simulator.
 *
 * It exposes the same closure and statistics services and lets tests configure
 * the service responses and inspect the most recent closure request.
 */
    class FakeSimulator : public rclcpp::Node
    {
    public:/**
   * @brief Construct the fake simulator and register both test services.
   */
  FakeSimulator() : Node("fake_qbhand_sim") {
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

  /**
   * @brief Set the statistics returned by the get-statistics service.
   * @param position Reported closure position in percent.
   * @param voltage Reported voltage in volts.
   * @param current Reported motor current.
   * @param velocity Reported closure velocity in percent.
   */
  void set_statistics(const double position, const double voltage,
                      const double current, const double velocity) {
                            const double current, const double velocity)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            position_ = position;
            voltage_ = voltage;
            current_ = current;
            velocity_ = velocity;
        }

  /**
   * @brief Get the number of received closure requests.
   * @return int Number of set-closure service calls handled.
   */
  int set_closure_calls() {
    std::lock_guard<std::mutex> lock(mutex_);
    return set_closure_calls_;
  }

  /**
   * @brief Get the most recent closure request.
   * @return SetClosure::Request Copy of the last received request.
   */
  SetClosure::Request last_request() {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_request_;
  }

 private:
  /** @brief Closure-command service exposed by the fake simulator. */
  rclcpp::Service<SetClosure>::SharedPtr set_closure_srv_;
  /** @brief Statistics service exposed by the fake simulator. */
  rclcpp::Service<GetStatistics>::SharedPtr get_statistics_srv_;

  /** @brief Synchronizes access to mutable fake-simulator state. */
  std::mutex mutex_;
  /** @brief Whether closure requests are accepted or rejected. */
  bool accept_{true};
  /** @brief Whether statistics position drift is enabled. */
  bool drifting_{false};
  /** @brief Number of closure requests received. */
  int set_closure_calls_{0};
  /** @brief Most recently received closure request. */
  SetClosure::Request last_request_;
  /** @brief Position returned by the statistics service. */
  double position_{0.0};
  /** @brief Voltage returned by the statistics service. */
  double voltage_{24.0};
  /** @brief Current returned by the statistics service. */
  double current_{250.0};
  /** @brief Velocity returned by the statistics service. */
  double velocity_{0.0};
};

}  // namespace

/**
 * @brief Test fixture for the simulated low-level qb SoftHand implementation.
 *
 * Creates a fake simulator, an executor, a separate LLD node, and the
 * LLDQBSoftHandSimulation under test.
 */
class LLDQBSoftHandSimulationTest : public testing::Test {
 public:
 protected:
  /** @brief Create the fake simulator and low-level implementation for a test.
   */
  void SetUp() override {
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

  /** @brief Stop the executor and destroy the nodes and implementation. */
  void TearDown() override {
    executor_.remove_node(sim_node_);
    executor_.remove_node(lld_node_);
    sim_node_.reset();
    lld_node_.reset();
    executor_.cancel();
    if (spin_thread_.joinable()) {
      spin_thread_.join();
    }
  }

  /**
   * @brief Get a thread-safe copy of the hand-state callback history.
   * @return std::vector<HandState> Recorded state transitions.
   */
  std::vector<HandState> states() {
    std::lock_guard<std::mutex> lock(states_mutex_);
    return states_;
  }

  /** @brief Fake ROS 2 simulator node. */
  std::shared_ptr<FakeSimulator> sim_node_;
  /** @brief Node used to construct the low-level simulation. */
  std::shared_ptr<rclcpp::Node> lld_node_;
  /** @brief Worker thread that spins the executor. */
  std::thread spin_thread_;
  /** @brief Multi-threaded executor processing both test nodes. */
  rclcpp::executors::MultiThreadedExecutor executor_;
  /** @brief Low-level simulated qb SoftHand implementation under test. */
  std::unique_ptr<LLDQBSoftHandSimulation> lld_;

  /** @brief Synchronizes access to recorded hand states. */
  std::mutex states_mutex_;
  /** @brief Hand states received through the state callback. */
  std::vector<HandState> states_;
};

/**
 * @brief Verify that the simulated hand is always reported initialized.
 */
TEST_F(LLDQBSoftHandSimulationTest, IsInitializedReturnsTrue)
{
    EXPECT_TRUE(lld_->is_initialized());
}

/**
 * @brief Verify that closure values are converted and sent to the simulator.
 *
 * Checks the closure position, speed, and 320 mA current value derived from
 * the 80 percent current request.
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
 * @brief Verify that voltage statistics are returned by the simulation.
 */
TEST_F(LLDQBSoftHandSimulationTest, GetVoltageSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

  EXPECT_DOUBLE_EQ(lld_->get_voltage(), 24.0);
}

/**
 * @brief Verify that current statistics are returned by the simulation.
 */
TEST_F(LLDQBSoftHandSimulationTest, GetCurrentSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

  EXPECT_DOUBLE_EQ(lld_->get_current(), 320.0);
}

/**
 * @brief Verify that velocity statistics are returned by the simulation.
 */
TEST_F(LLDQBSoftHandSimulationTest, GetClosureSuccessToSimulator)
{
    sim_node_->set_statistics(50.0, 24.0, 320.0, 12.5);

  EXPECT_DOUBLE_EQ(lld_->get_velocity(), 12.5);
}
