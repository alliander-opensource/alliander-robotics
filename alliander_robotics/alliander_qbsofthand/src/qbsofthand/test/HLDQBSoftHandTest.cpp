// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <thread>

#include "../../hld_client/include/HLDClient.hpp"
#include "../../hld_server/include/HLDServer.hpp"  //Better way to implement this?

#include "tests/test_package.hpp"

using InitQBSoftHand = hld_interfaces::srv::InitQBSoftHand;
using SetClosure = hld_interfaces::srv::SetClosure;
using SetQueue = hld_interfaces::srv::SetQueue;
using IsInitialized = hld_interfaces::srv::IsInitialized;
using GetPosition = hld_interfaces::srv::GetPosition;
using GetCurrent = hld_interfaces::srv::GetCurrent;
using GetVelocity = hld_interfaces::srv::GetVelocity;
using EmergencyStop = hld_interfaces::srv::EmergencyStop;

using namespace std::chrono_literals;

class HLDQBSoftHandTest : public testing::Test {
public:
  static void SetUpTestSuite() { rclcpp::init(0, nullptr); }

  static void TearDownTestSuite() { rclcpp::shutdown(); }

protected:
  void SetUp() override {
    server_node_ = std::make_shared<HLDServer>();
    tester_node_ = std::make_shared<PackageTester>();
    executor_.add_node(server_node_);
    executor_.add_node(tester_node_);
  }

  void TearDown() override {
    executor_.remove_node(server_node_);
    executor_.remove_node(tester_node_);
    server_node_.reset();
    tester_node_.reset();
  }

  void initialize_hand() {
    ASSERT_TRUE(tester_node_->waitForServices(5s));

    auto request = std::make_shared<InitQBSoftHand::Request>();
    request->device_name = "/dev/ttyACM0";
    request->baud_rate = 19200;

    auto future = tester_node_->send_init_request(request);
    ASSERT_EQ(executor_.spin_until_future_complete(future, 5s),
              rclcpp::FutureReturnCode::SUCCESS);
    auto response = future.get();
    ASSERT_NE(response, nullptr);
    ASSERT_TRUE(response->success) << response->message;
  }

  std::shared_ptr<HLDServer> server_node_;
  std::shared_ptr<PackageTester> tester_node_;
  rclcpp::executors::SingleThreadedExecutor executor_;

  double position_margin = 5.0;
  double current_margin = 3.0;
  double velocity_margin = 1.0;
};

TEST_F(HLDQBSoftHandTest, TestServiceInitialization) {
  ASSERT_TRUE(tester_node_->waitForServices(5s));
}

/**
 * @brief Testscenario 1A
 *
 */
TEST_F(HLDQBSoftHandTest, TestInitSuccess) {
  ASSERT_TRUE(tester_node_->waitForServices(5s));

  auto request = std::make_shared<InitQBSoftHand::Request>();
  request->device_name = "/dev/ttyACM0";
  request->baud_rate = 19200;

  auto send_request = tester_node_->send_init_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Initialization successful.");
}

/**
 * @brief Testscenario 1B
 *
 */
TEST_F(HLDQBSoftHandTest, TestInitWithInvalidDeviceFails) {
  ASSERT_TRUE(tester_node_->waitForServices(5s));

  auto request = std::make_shared<InitQBSoftHand::Request>();
  request->device_name = "/dev/failure_test";
  request->baud_rate = 3;

  auto send_request = tester_node_->send_init_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Initialization failed.", 0), 0u);
}

/**
 * @brief Testscenario 1C
 *
 */
TEST_F(HLDQBSoftHandTest, TestInitWithoutParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "init\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Init"), std::string::npos);
  EXPECT_NE(output.find("Info: Initializing the IQBSoftHand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Init. "
              "Expected: 2, Received: 0"),
            std::string::npos);
}

/**
 * @brief Testscenario 1D
 *
 */
TEST_F(HLDQBSoftHandTest, TestInitWithWrongParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "init /dev/ttyACM0 a\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Init"), std::string::npos);
  EXPECT_NE(output.find("Info: Initializing the IQBSoftHand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid parameter type for command Init. Expected a "
              "numeric value, but received: a"),
            std::string::npos);
}

/**
 * @brief Testscenario 1E
 *
 */
TEST_F(HLDQBSoftHandTest, TestInitInWrongState) {
  ASSERT_TRUE(tester_node_->waitForServices(5s));

  auto request = std::make_shared<InitQBSoftHand::Request>();
  request->device_name = "/dev/ttyACM0"; // which device is correct
  request->baud_rate = 19200;

  auto send_request = tester_node_->send_init_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);

  request = std::make_shared<InitQBSoftHand::Request>();
  request->device_name = "/dev/ttyACM0";
  request->baud_rate = 19200;

  send_request = tester_node_->send_init_request(request);
  result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 2A
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = 50.0;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");
}

/**
 * @brief Testscenario 2B
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWrongInput) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = -4;
  request->current = 10;
  request->velocity = 10;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(
      response->message,
      "Failed to set closure: Out of range value(s). Position must be "
      "between 0.0 and 100.0, velocity between 12.5 and 100.0, and current "
      "between 62.5 and 100.0.");
}

/**
 * @brief Testscenario 2C
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWithoutParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "set\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Set"), std::string::npos);
  EXPECT_NE(output.find("Info: Setting the closure of the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Set. "
              "Expected: 3, Received: 0"),
            std::string::npos);
}

/**
 * @brief Testscenario 2D
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWithWrongParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "set a b c\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Set"), std::string::npos);
  EXPECT_NE(output.find("Info: Setting the closure of the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid parameter type for command Set. Expected a "
              "numeric value, but received: a"),
            std::string::npos);
}

/**
 * @brief Testscenario 2E
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureInWrongState) {
  auto request = std::make_shared<SetClosure::Request>();

  request->closure = 50;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 3A
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetQueue::Request>();
  request->queueing = true;

  auto send_request = tester_node_->send_set_queue_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Queue set successfully.");
}

/**
 * @brief Testscenario 3B
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueWithoutParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "queue\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Queue"), std::string::npos);
  EXPECT_NE(output.find("Info: Setting the queue for the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Queue. "
              "Expected: 1, Received: 0"),
            std::string::npos);
}

/**
 * @brief Testscenario 3C
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueInWrongState) {
  auto request = std::make_shared<SetQueue::Request>();

  request->queueing = true;

  auto send_request = tester_node_->send_set_queue_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 4A
 *
 */
TEST_F(HLDQBSoftHandTest, TestIsInitializedSuccess) {
  initialize_hand();

  auto request = std::make_shared<IsInitialized::Request>();

  auto send_request = tester_node_->send_is_initialized_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->is_initialized, true);
  EXPECT_EQ(response->message, "Initialization retrieved successfully.");
}

/**
 * @brief Testscenario 4B
 *
 */
TEST_F(HLDQBSoftHandTest, TestIsInitializedWithParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "state x\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: State"), std::string::npos);
  EXPECT_NE(output.find("Info: Checking if the hand is initialized."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command State. "
              "Expected: 0, Received: 1"),
            std::string::npos);
}

/**
 * @brief Testscenario 5A
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = 50.0;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto position_request = std::make_shared<GetPosition::Request>();

  auto position_send_request =
      tester_node_->send_get_position_request(position_request);
  auto position_result_code =
      executor_.spin_until_future_complete(position_send_request, 5s);

  ASSERT_EQ(position_result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto position_response = position_send_request.get();
  ASSERT_NE(position_response, nullptr); // checks if not null

  EXPECT_TRUE(position_response->success);
  EXPECT_NEAR(position_response->position, 50.0, position_margin);
  EXPECT_EQ(position_response->message, "Position retrieved successfully.");
}

/**
 * @brief Testscenario 5B
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionWithParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "position x\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Position"), std::string::npos);
  EXPECT_NE(output.find("Info: Getting the position of the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Position. "
              "Expected: 0, Received: 1"),
            std::string::npos);
}

/**
 * @brief Testscenario 5C
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionInWrongState) {
  auto request = std::make_shared<GetPosition::Request>();

  auto send_request = tester_node_->send_get_position_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 6A
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = 50.0;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto current_request = std::make_shared<GetCurrent::Request>();

  auto current_send_request =
      tester_node_->send_get_current_request(current_request);
  auto current_result_code =
      executor_.spin_until_future_complete(current_send_request, 5s);

  ASSERT_EQ(current_result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto current_response = current_send_request.get();
  ASSERT_NE(current_response, nullptr); // checks if not null

  EXPECT_TRUE(current_response->success);
  // EXPECT_NEAR(current_response->current, 62.5, current_margin);
  EXPECT_EQ(current_response->message, "Current retrieved successfully.");
}

/**
 * @brief Testscenario 6B
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentWithParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "current x\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Current"), std::string::npos);
  EXPECT_NE(output.find("Info: Getting the current of the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Current. "
              "Expected: 0, Received: 1"),
            std::string::npos);
}

/**
 * @brief Testscenario 6C
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentInWrongState) {
  auto request = std::make_shared<GetCurrent::Request>();

  auto send_request = tester_node_->send_get_current_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 7A
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocitySuccess) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = 50.0;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto velocity_request = std::make_shared<GetVelocity::Request>();

  auto velocity_send_request =
      tester_node_->send_get_velocity_request(velocity_request);
  auto velocity_result_code =
      executor_.spin_until_future_complete(velocity_send_request, 5s);

  ASSERT_EQ(velocity_result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto velocity_response = velocity_send_request.get();
  ASSERT_NE(velocity_response, nullptr); // checks if not null

  EXPECT_TRUE(velocity_response->success);
  EXPECT_NEAR(velocity_response->velocity, 0, velocity_margin);
  EXPECT_EQ(velocity_response->message, "Velocity retrieved successfully.");
}

/**
 * @brief Testscenario 7B
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocityWithParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "velocity x\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Velocity"), std::string::npos);
  EXPECT_NE(output.find("Info: Getting the velocity of the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Velocity. "
              "Expected: 0, Received: 1"),
            std::string::npos);
}

/**
 * @brief Testscenario 7C
 *
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocityInWrongState) {
  auto request = std::make_shared<GetVelocity::Request>();

  auto send_request = tester_node_->send_get_velocity_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}

/**
 * @brief Testscenario 8A
 *
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetClosure::Request>();
  request->closure = 50.0;
  request->current = 62.5;
  request->velocity = 12.5;

  auto send_request = tester_node_->send_set_closure_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  auto stop_request = std::make_shared<EmergencyStop::Request>();

  auto stop_send_request =
      tester_node_->send_emergency_stop_request(stop_request);
  auto stop_result_code =
      executor_.spin_until_future_complete(stop_send_request, 5s);

  ASSERT_EQ(stop_result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto stop_response = stop_send_request.get();
  ASSERT_NE(stop_response, nullptr); // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(stop_response->message, "Emergency stop executed successfully.");
}

/**
 * @brief Testscenario 8B
 *
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopWithParameters) {
  HLDClient client;

  std::istringstream simulated_input(
      "stop x\n"
      "exit\n");

  std::streambuf* original_cin = std::cin.rdbuf();
  std::cin.rdbuf(simulated_input.rdbuf());

  testing::internal::CaptureStderr();

  client.run();

  const std::string output = testing::internal::GetCapturedStderr();

  std::cin.rdbuf(original_cin);

  EXPECT_NE(output.find("Received command: Stop"), std::string::npos);
  EXPECT_NE(output.find("Info: Executing emergency stop on the hand."),
            std::string::npos);
  EXPECT_NE(output.find("Invalid number of parameters for command Stop. "
              "Expected: 0, Received: 1"),
            std::string::npos);
}

/**
 * @brief Testscenario 8C
 *
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopInWrongState) {
  auto request = std::make_shared<EmergencyStop::Request>();

  auto send_request = tester_node_->send_emergency_stop_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS); // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr); // checks if not null

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
            0u);
}
