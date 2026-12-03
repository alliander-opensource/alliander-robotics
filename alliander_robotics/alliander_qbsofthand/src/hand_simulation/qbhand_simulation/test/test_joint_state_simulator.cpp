// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <future>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include "gtest/gtest.h"
#include "qbhand_interfaces/srv/get_statistics.hpp"
#include "qbhand_interfaces/srv/set_closure.hpp"
#include "qbhand_simulation/joint_state_simulator.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_srvs/srv/empty.hpp"

using qbhand_simulation::JointStateSimulator;
using SetClosure = qbhand_interfaces::srv::SetClosure;
using GetStatistics = qbhand_interfaces::srv::GetStatistics;

class JointStateSimulatorTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() { rclcpp::init(0, nullptr); }

  static void TearDownTestSuite() { rclcpp::shutdown(); }

  void SetUp() override {
    const uint64_t test_id = next_test_id_++;
    const std::string suffix = std::to_string(test_id);
    urdf_path_ = std::filesystem::temp_directory_path() /
                 ("qbhand_simulator_test_" + suffix + ".urdf");
    write_test_urdf();

    const std::string node_suffix = "_" + suffix;
    set_closure_service_ = "/qbhand_sim_test/set_closure" + node_suffix;
    statistics_service_ = "/qbhand_sim_test/get_statistics" + node_suffix;
    stop_service_ = "/qbhand_sim_test/stop" + node_suffix;
    joint_states_topic_ = "/qbhand_sim_test/joint_states" + node_suffix;

    rclcpp::NodeOptions options;
    options.parameter_overrides(std::vector<rclcpp::Parameter>{
        rclcpp::Parameter("urdf_path", urdf_path_.string()),
        rclcpp::Parameter("set_closure_service", set_closure_service_),
        rclcpp::Parameter("get_statistics_service", statistics_service_),
        rclcpp::Parameter("stop_service", stop_service_),
        rclcpp::Parameter("joint_states_topic", joint_states_topic_),
        rclcpp::Parameter("publish_rate", 100.0),
        rclcpp::Parameter("full_stroke_duration", 1.1),
        rclcpp::Parameter("initial_position_radians", 0.1236),
        rclcpp::Parameter("current_limit_ma", 300)});

    simulator_ = std::make_shared<JointStateSimulator>(options);
    client_node_ =
        std::make_shared<rclcpp::Node>("qbhand_simulator_test_client" + suffix);
    set_closure_client_ =
        client_node_->create_client<SetClosure>(set_closure_service_);
    statistics_client_ =
        client_node_->create_client<GetStatistics>(statistics_service_);
    stop_client_ =
        client_node_->create_client<std_srvs::srv::Empty>(stop_service_);
    joint_state_subscription_ =
        client_node_->create_subscription<sensor_msgs::msg::JointState>(
            joint_states_topic_, 10,
            [this](sensor_msgs::msg::JointState::ConstSharedPtr message) {
              std::lock_guard<std::mutex> lock(joint_state_mutex_);
              last_joint_state_ = *message;
              joint_state_received_ = true;
              joint_state_condition_.notify_all();
            });

    executor_ = std::make_shared<rclcpp::executors::SingleThreadedExecutor>();
    executor_->add_node(simulator_);
    executor_->add_node(client_node_);
    executor_thread_ = std::thread([this]() { executor_->spin(); });

    ASSERT_TRUE(set_closure_client_->wait_for_service(std::chrono::seconds(2)));
    ASSERT_TRUE(statistics_client_->wait_for_service(std::chrono::seconds(2)));
    ASSERT_TRUE(stop_client_->wait_for_service(std::chrono::seconds(2)));
  }

  void TearDown() override {
    if (executor_) {
      executor_->cancel();
    }
    if (executor_thread_.joinable()) {
      executor_thread_.join();
    }
    joint_state_subscription_.reset();
    stop_client_.reset();
    statistics_client_.reset();
    set_closure_client_.reset();
    client_node_.reset();
    simulator_.reset();
    executor_.reset();
    std::error_code error;
    std::filesystem::remove(urdf_path_, error);
  }

  std::shared_ptr<SetClosure::Response> send_position(
      double position, double speed = 100.0, uint32_t max_current_ma = 300) {
    auto request = std::make_shared<SetClosure::Request>();
    request->position = position;
    request->speed = speed;
    request->max_current_ma = max_current_ma;
    auto future = set_closure_client_->async_send_request(request);
    if (future.wait_for(std::chrono::seconds(2)) != std::future_status::ready) {
      return nullptr;
    }
    return future.get();
  }

  std::shared_ptr<GetStatistics::Response> get_statistics() {
    auto request = std::make_shared<GetStatistics::Request>();
    auto future = statistics_client_->async_send_request(request);
    if (future.wait_for(std::chrono::seconds(2)) != std::future_status::ready) {
      return nullptr;
    }
    return future.get();
  }

  bool send_stop() {
    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto future = stop_client_->async_send_request(request);
    if (future.wait_for(std::chrono::seconds(2)) != std::future_status::ready) {
      return false;
    }
    (void)future.get();
    return true;
  }

  void write_test_urdf() {
    std::ofstream urdf_file(urdf_path_);
    urdf_file << R"(
<robot name="qbhand_test">
  <link name="base"/>
  <link name="control_link"/>
  <link name="finger_link"/>
  <joint name="qbhand_synergy_joint" type="revolute">
    <parent link="base"/><child link="control_link"/>
    <axis xyz="0 0 1"/><limit lower="0" upper="1" effort="1" velocity="1"/>
  </joint>
  <joint name="finger_joint" type="revolute">
    <parent link="control_link"/><child link="finger_link"/>
    <axis xyz="0 0 1"/><limit lower="0" upper="2" effort="1" velocity="1"/>
    <mimic joint="qbhand_synergy_joint" multiplier="2" offset="0"/>
  </joint>
</robot>
)";
  }

  inline static std::atomic<uint64_t> next_test_id_{0};
  std::filesystem::path urdf_path_;
  std::string set_closure_service_;
  std::string statistics_service_;
  std::string stop_service_;
  std::string joint_states_topic_;
  std::shared_ptr<JointStateSimulator> simulator_;
  std::shared_ptr<rclcpp::Node> client_node_;
  rclcpp::Client<SetClosure>::SharedPtr set_closure_client_;
  rclcpp::Client<GetStatistics>::SharedPtr statistics_client_;
  rclcpp::Client<std_srvs::srv::Empty>::SharedPtr stop_client_;
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr
      joint_state_subscription_;
  std::shared_ptr<rclcpp::executors::SingleThreadedExecutor> executor_;
  std::thread executor_thread_;
  std::mutex joint_state_mutex_;
  std::condition_variable joint_state_condition_;
  sensor_msgs::msg::JointState last_joint_state_;
  bool joint_state_received_{false};
};

TEST_F(JointStateSimulatorTest, ConstructorRejectsMissingUrdf) {
  rclcpp::NodeOptions options;
  options.parameter_overrides(
      std::vector<rclcpp::Parameter>{rclcpp::Parameter("urdf_path", "")});
  EXPECT_THROW(std::make_shared<JointStateSimulator>(options),
               std::runtime_error);
}

TEST_F(JointStateSimulatorTest, RejectsInvalidSetClosureRequests) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double infinity = std::numeric_limits<double>::infinity();
  const std::vector<std::tuple<double, double, uint32_t>> invalid_requests = {
      {-0.01, 100.0, 300},    {100.01, 100.0, 300},  {nan, 100.0, 300},
      {infinity, 100.0, 300}, {50.0, 12.49, 300},    {50.0, 100.01, 300},
      {50.0, nan, 300},       {50.0, infinity, 300}, {50.0, 100.0, 249},
      {50.0, 100.0, 401},     {50.0, 100.0, 301}};

  for (const auto& [position, speed, current] : invalid_requests) {
    const auto response = send_position(position, speed, current);
    ASSERT_NE(response, nullptr);
    EXPECT_FALSE(response->accepted)
        << "position=" << position << ", speed=" << speed
        << ", current=" << current;
  }
}

TEST_F(JointStateSimulatorTest, AcceptsValidPositionCommand) {
  const auto open_response = send_position(0.0, 12.5, 250);

  ASSERT_NE(open_response, nullptr);
  EXPECT_TRUE(open_response->accepted);
  EXPECT_DOUBLE_EQ(open_response->accepted_position, 0.0);
  EXPECT_NEAR(open_response->estimated_duration_sec, 0.0, 0.11);

  const auto response = send_position(100.0, 100.0, 300);

  ASSERT_NE(response, nullptr);
  EXPECT_TRUE(response->accepted);
  EXPECT_DOUBLE_EQ(response->accepted_position, 100.0);
  EXPECT_NEAR(response->estimated_duration_sec, 1.1, 0.11);
}

TEST_F(JointStateSimulatorTest, ReportsLiveClosureAndNonnegativeSpeed) {
  const auto idle_response = get_statistics();
  ASSERT_NE(idle_response, nullptr);
  EXPECT_DOUBLE_EQ(idle_response->position, 0.0);
  EXPECT_DOUBLE_EQ(idle_response->voltage, 24.0);
  EXPECT_DOUBLE_EQ(idle_response->current, 250.0);
  EXPECT_DOUBLE_EQ(idle_response->velocity, 0.0);

  ASSERT_NE(send_position(100.0), nullptr);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));

  const auto closing_response = get_statistics();

  ASSERT_NE(closing_response, nullptr);
  EXPECT_GE(closing_response->position, 0.0);
  EXPECT_LE(closing_response->position, 100.0);
  EXPECT_GT(closing_response->position, 0.0);
  EXPECT_DOUBLE_EQ(closing_response->voltage, 24.0);
  EXPECT_DOUBLE_EQ(closing_response->current, 300.0);
  EXPECT_GT(closing_response->velocity, 0.0);

  std::this_thread::sleep_for(std::chrono::milliseconds(400));
  ASSERT_NE(send_position(0.0), nullptr);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  const auto opening_response = get_statistics();

  ASSERT_NE(opening_response, nullptr);
  EXPECT_GT(opening_response->velocity, 0.0);
}

TEST_F(JointStateSimulatorTest, StopClearsActiveMotion) {
  ASSERT_NE(send_position(100.0), nullptr);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));

  const auto moving_response = get_statistics();
  ASSERT_NE(moving_response, nullptr);
  ASSERT_GT(moving_response->velocity, 0.0);
  ASSERT_TRUE(send_stop());

  const auto stopped_response = get_statistics();
  ASSERT_NE(stopped_response, nullptr);
  EXPECT_DOUBLE_EQ(stopped_response->velocity, 0.0);
  const double stopped_position = stopped_response->position;

  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  const auto still_stopped_response = get_statistics();
  ASSERT_NE(still_stopped_response, nullptr);
  EXPECT_DOUBLE_EQ(still_stopped_response->velocity, 0.0);
  EXPECT_NEAR(still_stopped_response->position, stopped_position, 1e-9);
}

TEST_F(JointStateSimulatorTest, PublishesControlAndMimicJointPositions) {
  std::unique_lock<std::mutex> lock(joint_state_mutex_);
  ASSERT_TRUE(joint_state_condition_.wait_for(
      lock, std::chrono::seconds(2),
      [this]() { return joint_state_received_; }));

  const auto control_joint =
      std::find(last_joint_state_.name.begin(), last_joint_state_.name.end(),
                "qbhand_synergy_joint");
  const auto finger_joint =
      std::find(last_joint_state_.name.begin(), last_joint_state_.name.end(),
                "finger_joint");
  ASSERT_NE(control_joint, last_joint_state_.name.end());
  ASSERT_NE(finger_joint, last_joint_state_.name.end());

  const size_t control_index =
      static_cast<size_t>(control_joint - last_joint_state_.name.begin());
  const size_t finger_index =
      static_cast<size_t>(finger_joint - last_joint_state_.name.begin());
  EXPECT_NEAR(last_joint_state_.position[finger_index],
              2.0 * last_joint_state_.position[control_index], 1e-9);
}
