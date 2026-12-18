// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <system_error>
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

/**
 * @brief Integration-test fixture for the joint-state simulator.
 *
 * Creates an isolated URDF, ROS 2 simulator and client nodes, service clients,
 * a joint-state subscription, and an executor for each test.
 */
class JointStateSimulatorTest : public ::testing::Test {
 protected:
  /** @brief Initialize the process-wide ROS 2 client library. */
  static void SetUpTestSuite() { rclcpp::init(0, nullptr); }

  /** @brief Shut down the process-wide ROS 2 client library. */
  static void TearDownTestSuite() { rclcpp::shutdown(); }

  /** @brief Ensure any temporary directory is removed even if SetUp throws. */
  ~JointStateSimulatorTest() override { cleanup_temp_dir(); }

  /**
   * @brief Create the isolated URDF and all ROS 2 test objects.
   *
   * Configures unique service and topic names, starts the executor thread, and
   * waits for the simulator services to become available.
   */
  void SetUp() override {
    const uint64_t test_id = next_test_id_++;
    const std::string suffix = std::to_string(test_id);
    const char* home_dir = std::getenv("HOME");
    const std::filesystem::path base_dir =
        (home_dir != nullptr && home_dir[0] != '\0')
            ? std::filesystem::path(home_dir)
            : std::filesystem::current_path();
    std::string temp_dir_template =
        (base_dir / "qbhand_simulator_test_XXXXXX").string();
    const char* created_temp_dir = ::mkdtemp(temp_dir_template.data());
    if (created_temp_dir == nullptr) {
      throw std::system_error(errno, std::generic_category(), "mkdtemp");
    }
    temp_dir_ = created_temp_dir;
    urdf_path_ = temp_dir_ / "test.urdf";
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

  /** @brief Stop the executor, release ROS 2 objects, and remove the test
   * URDF. */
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
    cleanup_temp_dir();
  }

  /** @brief Remove the temporary test directory if it exists. */
  void cleanup_temp_dir() {
    if (!temp_dir_.empty()) {
      std::error_code error;
      std::filesystem::remove_all(temp_dir_, error);
      temp_dir_.clear();
    }
  }

  /**
   * @brief Send a closure-position request to the simulator.
   * @param position Hardware closure position in percent.
   * @param speed Closure speed in percent.
   * @param max_current_ma Requested maximum motor current in milliamperes.
   * @return SetClosure::Response::SharedPtr Service response, or nullptr if the
   * call times out.
   */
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

  /**
   * @brief Request live simulator statistics.
   * @return GetStatistics::Response::SharedPtr Statistics response, or nullptr
   * if the call times out.
   */
  std::shared_ptr<GetStatistics::Response> get_statistics() {
    auto request = std::make_shared<GetStatistics::Request>();
    auto future = statistics_client_->async_send_request(request);
    if (future.wait_for(std::chrono::seconds(2)) != std::future_status::ready) {
      return nullptr;
    }
    return future.get();
  }

  /**
   * @brief Send an emergency-stop request to the simulator.
   * @return true If the service call succeeds; false if it times out.
   */
  bool send_stop() {
    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto future = stop_client_->async_send_request(request);
    if (future.wait_for(std::chrono::seconds(2)) != std::future_status::ready) {
      return false;
    }
    (void)future.get();
    return true;
  }

  /**
   * @brief Write the isolated test URDF to the temporary fixture path.
   *
   * The URDF contains an independent synergy joint and a finger mimic joint
   * with a multiplier of two.
   */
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

  /** @brief Atomic counter used to create unique paths, nodes, services, and
   * topics. */
  inline static std::atomic<uint64_t> next_test_id_{0};
  /** @brief Private temporary directory containing the test URDF. */
  std::filesystem::path temp_dir_;
  /** @brief Path to the temporary URDF used by this test instance. */
  std::filesystem::path urdf_path_;
  /** @brief Unique closure-service name for this test instance. */
  std::string set_closure_service_;
  /** @brief Unique statistics-service name for this test instance. */
  std::string statistics_service_;
  /** @brief Unique stop-service name for this test instance. */
  std::string stop_service_;
  /** @brief Unique joint-state topic name for this test instance. */
  std::string joint_states_topic_;
  /** @brief Simulator node under test. */
  std::shared_ptr<JointStateSimulator> simulator_;
  /** @brief Client node hosting service and topic subscriptions. */
  std::shared_ptr<rclcpp::Node> client_node_;
  /** @brief Client for closure-position requests. */
  rclcpp::Client<SetClosure>::SharedPtr set_closure_client_;
  /** @brief Client for live statistics requests. */
  rclcpp::Client<GetStatistics>::SharedPtr statistics_client_;
  /** @brief Client for emergency-stop requests. */
  rclcpp::Client<std_srvs::srv::Empty>::SharedPtr stop_client_;
  /** @brief Subscription receiving published joint states. */
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr
      joint_state_subscription_;
  /** @brief Executor that processes simulator and client callbacks. */
  std::shared_ptr<rclcpp::executors::SingleThreadedExecutor> executor_;
  /** @brief Worker thread in which the executor spins. */
  std::thread executor_thread_;
  /** @brief Synchronizes access to the latest joint-state message. */
  std::mutex joint_state_mutex_;
  /** @brief Wake-up mechanism for joint-state publication tests. */
  std::condition_variable joint_state_condition_;
  /** @brief Most recently received joint-state message. */
  sensor_msgs::msg::JointState last_joint_state_;
  /** @brief Whether at least one joint-state message has been received. */
  bool joint_state_received_{false};
};

/**
 * @brief Verify that construction rejects an empty URDF path.
 *
 * The simulator must throw std::runtime_error instead of starting without a
 * required expanded-URDF file.
 */
TEST_F(JointStateSimulatorTest, ConstructorRejectsMissingUrdf) {
  rclcpp::NodeOptions options;
  options.parameter_overrides(
      std::vector<rclcpp::Parameter>{rclcpp::Parameter("urdf_path", "")});
  EXPECT_THROW(std::make_shared<JointStateSimulator>(options),
               std::runtime_error);
}

/**
 * @brief Verify that invalid closure, speed, and current values are rejected.
 *
 * Tests negative and excessive positions, nonfinite values, out-of-range
 * speeds, invalid current limits, and a limit above the configured ceiling.
 */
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

/**
 * @brief Verify acceptance and duration estimates for valid position commands.
 *
 * Checks a fully open command and a fully closed command at the configured
 * full-stroke duration.
 */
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

/**
 * @brief Verify live closure statistics and motion velocity.
 *
 * Checks the idle state, then closing and opening motions for valid position,
 * voltage, current, and nonnegative velocity values.
 */
TEST_F(JointStateSimulatorTest, ReportsLiveClosureAndNonnegativeSpeed) {
  const auto idle_response = get_statistics();
  ASSERT_NE(idle_response, nullptr);
  EXPECT_DOUBLE_EQ(idle_response->position, 0.0);
  EXPECT_DOUBLE_EQ(idle_response->voltage, 24.0);
  EXPECT_DOUBLE_EQ(idle_response->current, 300.0);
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
  ASSERT_NE(send_position(0.0, 12.5), nullptr);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  const auto opening_response = get_statistics();

  ASSERT_NE(opening_response, nullptr);
  EXPECT_GT(opening_response->velocity, 0.0);
}

/**
 * @brief Verify that stop clears an active motion.
 *
 * Starts a closing motion, requests a stop, and confirms that velocity becomes
 * zero and position remains unchanged afterward.
 */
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

/**
 * @brief Verify control and mimic-joint positions in published joint states.
 *
 * Waits for a joint-state message and confirms that finger_joint position is
 * twice qbhand_synergy_joint position.
 */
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
