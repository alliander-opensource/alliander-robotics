// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <thread>

#include "../../hld_client/include/HLDClient.hpp"
#include "../../hld_server/include/HLDServer.hpp"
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

/**
 * @brief Integration-test fixture for the qb SoftHand HLD server.
 *
 * Initializes and tears down the ROS 2 context for the test suite, creates an
 * HLD server and typed test client, and executes service calls through a
 * single-threaded executor.
 */
class HLDQBSoftHandTest : public testing::Test {
 public:
  /** @brief Initialize the process-wide ROS 2 client library for the suite. */
  static void SetUpTestSuite() { rclcpp::init(0, nullptr); }

  /** @brief Shut down the process-wide ROS 2 client library. */
  static void TearDownTestSuite() { rclcpp::shutdown(); }

 protected:
  /** @brief Create and register the HLD server and test client nodes. */
  void SetUp() override {
    server_node_ = std::make_shared<HLDServer>();
    tester_node_ = std::make_shared<PackageTester>();
    executor_.add_node(server_node_);
    executor_.add_node(tester_node_);
  }

  /** @brief Remove and destroy the HLD server and test client nodes. */
  void TearDown() override {
    executor_.remove_node(server_node_);
    executor_.remove_node(tester_node_);
    server_node_.reset();
    tester_node_.reset();
  }

  /**
   * @brief Initialize the simulated hand through the HLD service.
   *
   * Waits for the initialization service, sends a request for
   * /dev/ttyACM0 at 19200 baud, and asserts that the operation completes
   * successfully.
   */
  void initialize_hand() {
    ASSERT_TRUE(tester_node_->waitForServices(5s));
    std::shared_ptr<InitQBSoftHand::Response> response;
    init_qbsofthand("/dev/ttyACM0", 19200, response);
    ASSERT_TRUE(response->success) << response->message;
  }

  /**
   * @brief Send an initialization request and complete the service call.
   * @param device_name Device name to use for the hand connection.
   * @param baud_rate Baud rate to use for the hand connection.
   * @param response Response returned by the initialization service.
   */
  void init_qbsofthand(const std::string& device_name, int32_t baud_rate,
                       std::shared_ptr<InitQBSoftHand::Response>& response) {
    ASSERT_TRUE(tester_node_->waitForServices(5s));

    auto request = std::make_shared<InitQBSoftHand::Request>();
    request->device_name = device_name;
    request->baud_rate = baud_rate;

    auto future = tester_node_->send_init_request(request);
    ASSERT_EQ(executor_.spin_until_future_complete(future, 5s),
              rclcpp::FutureReturnCode::SUCCESS);
    response = future.get();
    ASSERT_NE(response, nullptr);
  }

  /**
   * @brief Run an invalid-parameter CLI scenario and verify its diagnostics.
   * @param input CLI input to provide to the client.
   * @param command Command expected to be received.
   * @param info Informational diagnostic expected in the output.
   * @param parameter_error Parameter error expected in the output.
   */
  void expect_cli_parameter_error(const std::string& input,
                                  const std::string& command,
                                  const std::string& info,
                                  const std::string& parameter_error) {
    HLDClient client;
    std::istringstream simulated_input(input + "exit\n");

    std::streambuf* original_cin = std::cin.rdbuf();
    std::cin.rdbuf(simulated_input.rdbuf());
    testing::internal::CaptureStderr();

    client.run();

    const std::string output = testing::internal::GetCapturedStderr();
    std::cin.rdbuf(original_cin);

    EXPECT_NE(output.find("Received command: " + command), std::string::npos);
    EXPECT_NE(output.find(info), std::string::npos);
    EXPECT_NE(output.find(parameter_error), std::string::npos);
  }

  /**
   * @brief Send a closure request and complete the asynchronous service call.
   * @param closure Requested hand closure.
   * @param current Requested motor current.
   * @param velocity Requested motor velocity.
   * @param response Receives the service response.
   */
  void set_closure(double closure, double current, double velocity,
                   std::shared_ptr<SetClosure::Response>& response) {
    auto request = std::make_shared<SetClosure::Request>();
    request->closure = closure;
    request->current = current;
    request->velocity = velocity;

    auto send_request = tester_node_->send_set_closure_request(request);
    ASSERT_EQ(executor_.spin_until_future_complete(send_request, 5s),
              rclcpp::FutureReturnCode::SUCCESS);

    response = send_request.get();
    ASSERT_NE(response, nullptr);
  }

  /**
   * @brief Verify that a service call is rejected in the current state.
   * @tparam SendRequest Callable that sends the service request and returns its
   * future.
   * @param send_request Callable that sends the service request.
   */
  template <typename SendRequest>
  void expect_event_not_possible_in_current_state(SendRequest send_request) {
    auto future = send_request();
    ASSERT_EQ(executor_.spin_until_future_complete(future, 5s),
              rclcpp::FutureReturnCode::SUCCESS);

    auto response = future.get();
    ASSERT_NE(response, nullptr);
    EXPECT_FALSE(response->success);
    EXPECT_EQ(response->message.rfind("Event not possible in current state", 0),
              0u);
  }

  /** @brief HLD server node under test. */
  std::shared_ptr<HLDServer> server_node_;
  /** @brief Typed ROS 2 client node used to call HLD services. */
  std::shared_ptr<PackageTester> tester_node_;
  /** @brief Executor that processes callbacks for both test nodes. */
  rclcpp::executors::SingleThreadedExecutor executor_;

  /** @brief Acceptable position difference for test assertions, in percent. */
  double position_margin = 5.0;
  /** @brief Acceptable current difference for test assertions. */
  double current_margin = 3.0;
  /** @brief Acceptable velocity difference for test assertions. */
  double velocity_margin = 1.0;
};

/**
 * @brief Verify that the HLD service set is available.
 *
 * Waits up to five seconds for the initialization service to be discoverable.
 */
TEST_F(HLDQBSoftHandTest, TestServiceInitialization) {
  ASSERT_TRUE(tester_node_->waitForServices(5s));
}

/**
 * @brief Test scenario 1A: initialize the hand successfully.
 *
 * Sends a valid serial device and baud-rate request and verifies a successful
 * initialization response.
 */
TEST_F(HLDQBSoftHandTest, TestInitSuccess) {
  std::shared_ptr<InitQBSoftHand::Response> response;
  init_qbsofthand("/dev/ttyACM0", 19200, response);

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Initialization successful.");
}

/**
 * @brief Test scenario 1B: reject initialization for an invalid device.
 *
 * Sends an unreachable device path and invalid baud rate, then verifies that
 * initialization fails with an explanatory response.
 */
TEST_F(HLDQBSoftHandTest, TestInitWithInvalidDeviceFails) {
  std::shared_ptr<InitQBSoftHand::Response> response;
  init_qbsofthand("/dev/failure_test", 3, response);

  EXPECT_FALSE(response->success);
  EXPECT_EQ(response->message.rfind("Initialization failed.", 0), 0u);
}

/**
 * @brief Test scenario 1C: reject init CLI input with a nonnumeric baud rate.
 *
 * Runs init with a textual baud-rate argument and verifies the parameter-type
 * diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestInitWithWrongParameters) {
  expect_cli_parameter_error(
      "init /dev/ttyACM0 a\n", "Init", "Info: Initializing the IQBSoftHand.",
      "Invalid parameter type for command Init. Expected a numeric value, but "
      "received: a");
}

/**
 * @brief Test scenario 1D: reject initialization outside the valid state.
 *
 * Initializes the hand once, then attempts a second initialization and verifies
 * that the state machine rejects the duplicate event.
 */
TEST_F(HLDQBSoftHandTest, TestInitInWrongState) {
  initialize_hand();
  expect_event_not_possible_in_current_state([this]() {
    auto request = std::make_shared<InitQBSoftHand::Request>();
    request->device_name = "/dev/ttyACM0";
    request->baud_rate = 19200;
    return tester_node_->send_init_request(request);
  });
}

/**
 * @brief Test scenario 2A: set closure successfully.
 *
 * Initializes the hand and sends valid position, velocity, and current values.
 *
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureSuccess) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(50.0, 62.5, 12.5, response);

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");
}

/**
 * @brief Test scenario 2B: reject an out-of-range closure command.
 *
 * Initializes the hand and verifies that invalid closure, velocity, and current
 * values produce an out-of-range response.
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWrongInput) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(-4.0, 10.0, 10.0, response);

  EXPECT_FALSE(response->success);
  EXPECT_EQ(
      response->message,
      "Failed to set closure: Out of range value(s). Position must be "
      "between 0.0 and 100.0, velocity between 12.5 and 100.0, and current "
      "between 62.5 and 100.0.");
}

/**
 * @brief Test scenario 2C: reject set-closure CLI input without parameters.
 *
 * Runs the set command without arguments and verifies the parameter-count
 * diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWithoutParameters) {
  expect_cli_parameter_error(
      "set\n", "Set", "Info: Setting the closure of the hand.",
      "Invalid number of parameters for command Set. Expected: 3, Received: 0");
}

/**
 * @brief Test scenario 2D: reject nonnumeric set-closure CLI parameters.
 *
 * Runs set with textual position, velocity, and current arguments and verifies
 * the parameter-type diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureWithWrongParameters) {
  expect_cli_parameter_error(
      "set a b c\n", "Set", "Info: Setting the closure of the hand.",
      "Invalid parameter type for command Set. Expected a numeric value, but "
      "received: a");
}

/**
 * @brief Test scenario 2E: reject closure commands outside the valid state.
 *
 * Sends a closure request before initialization and verifies that the state
 * machine rejects it.
 */
TEST_F(HLDQBSoftHandTest, TestSetClosureInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    auto request = std::make_shared<SetClosure::Request>();
    request->closure = 50;
    request->current = 62.5;
    request->velocity = 12.5;
    return tester_node_->send_set_closure_request(request);
  });
}

/**
 * @brief Test scenario 3A: enable command queueing successfully.
 *
 * Initializes the hand and sends a valid queueing request.
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueSuccess) {
  initialize_hand();

  auto request = std::make_shared<SetQueue::Request>();
  request->queueing = true;

  auto send_request = tester_node_->send_set_queue_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr);  // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Queue set successfully.");
}

/**
 * @brief Test scenario 3B: reject queue CLI input without parameters.
 *
 * Runs the queue command without its required boolean argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueWithoutParameters) {
  expect_cli_parameter_error(
      "queue\n", "Queue", "Info: Setting the queue for the hand.",
      "Invalid number of parameters for command Queue. Expected: 1, Received: "
      "0");
}

/**
 * @brief Test scenario 3C: reject queue commands outside the valid state.
 *
 * Sends a queue request before initialization and verifies state-machine
 * rejection.
 */
TEST_F(HLDQBSoftHandTest, TestSetQueueInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    auto request = std::make_shared<SetQueue::Request>();
    request->queueing = true;
    return tester_node_->send_set_queue_request(request);
  });
}

/**
 * @brief Test scenario 4A: retrieve successful initialization status.
 *
 * Initializes the hand, then queries and verifies the initialization response.
 */
TEST_F(HLDQBSoftHandTest, TestIsInitializedSuccess) {
  initialize_hand();

  auto request = std::make_shared<IsInitialized::Request>();

  auto send_request = tester_node_->send_is_initialized_request(request);
  auto result_code = executor_.spin_until_future_complete(send_request, 5s);

  ASSERT_EQ(result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto response = send_request.get();
  ASSERT_NE(response, nullptr);  // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->is_initialized, true);
  EXPECT_EQ(response->message, "Initialization retrieved successfully.");
}

/**
 * @brief Test scenario 4B: reject state CLI input containing parameters.
 *
 * Runs the state command with an unexpected argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestIsInitializedWithParameters) {
  expect_cli_parameter_error(
      "state x\n", "State", "Info: Checking if the hand is initialized.",
      "Invalid number of parameters for command State. Expected: 0, Received: "
      "1");
}

/**
 * @brief Test scenario 5A: retrieve the hand position after closing.
 *
 * Initializes the hand, sends a 50 percent closure command, waits for motion,
 * and verifies the reported position.
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionSuccess) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(50.0, 62.5, 12.5, response);

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto position_request = std::make_shared<GetPosition::Request>();

  auto position_send_request =
      tester_node_->send_get_position_request(position_request);
  auto position_result_code =
      executor_.spin_until_future_complete(position_send_request, 5s);

  ASSERT_EQ(position_result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto position_response = position_send_request.get();
  ASSERT_NE(position_response, nullptr);  // checks if not null

  EXPECT_TRUE(position_response->success);
  EXPECT_NEAR(position_response->position, 50.0, position_margin);
  EXPECT_EQ(position_response->message, "Position retrieved successfully.");
}

/**
 * @brief Test scenario 5B: reject position CLI input containing parameters.
 *
 * Runs the position command with an unexpected argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionWithParameters) {
  expect_cli_parameter_error(
      "position x\n", "Position", "Info: Getting the position of the hand.",
      "Invalid number of parameters for command Position. Expected: 0, "
      "Received: 1");
}

/**
 * @brief Test scenario 5C: reject position queries outside the valid state.
 *
 * Queries position before initialization and verifies state-machine rejection.
 */
TEST_F(HLDQBSoftHandTest, TestGetPositionInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    return tester_node_->send_get_position_request(
        std::make_shared<GetPosition::Request>());
  });
}

/**
 * @brief Test scenario 6A: retrieve motor current after a closure command.
 *
 * Initializes the hand, sends a closure command, waits for motion, and verifies
 * that the current service returns successfully.
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentSuccess) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(50.0, 62.5, 12.5, response);

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto current_request = std::make_shared<GetCurrent::Request>();

  auto current_send_request =
      tester_node_->send_get_current_request(current_request);
  auto current_result_code =
      executor_.spin_until_future_complete(current_send_request, 5s);

  ASSERT_EQ(current_result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto current_response = current_send_request.get();
  ASSERT_NE(current_response, nullptr);  // checks if not null

  EXPECT_TRUE(current_response->success);
  // EXPECT_NEAR(current_response->current, 62.5, current_margin);
  EXPECT_EQ(current_response->message, "Current retrieved successfully.");
}

/**
 * @brief Test scenario 6B: reject current CLI input containing parameters.
 *
 * Runs the current command with an unexpected argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentWithParameters) {
  expect_cli_parameter_error(
      "current x\n", "Current", "Info: Getting the current of the hand.",
      "Invalid number of parameters for command Current. Expected: 0, "
      "Received: 1");
}

/**
 * @brief Test scenario 6C: reject current queries outside the valid state.
 *
 * Queries current before initialization and verifies state-machine rejection.
 */
TEST_F(HLDQBSoftHandTest, TestGetCurrentInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    return tester_node_->send_get_current_request(
        std::make_shared<GetCurrent::Request>());
  });
}

/**
 * @brief Test scenario 7A: verify that hand velocity is reported after motion.
 *
 * Initializes the hand, closes it to 50 percent, waits for motion to finish,
 * and verifies that the resulting velocity is near zero.
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocitySuccess) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(50.0, 62.5, 12.5, response);

  EXPECT_TRUE(response->success);
  EXPECT_EQ(response->message, "Closure set successfully.");

  std::this_thread::sleep_for(3s);

  auto velocity_request = std::make_shared<GetVelocity::Request>();

  auto velocity_send_request =
      tester_node_->send_get_velocity_request(velocity_request);
  auto velocity_result_code =
      executor_.spin_until_future_complete(velocity_send_request, 5s);

  ASSERT_EQ(velocity_result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto velocity_response = velocity_send_request.get();
  ASSERT_NE(velocity_response, nullptr);  // checks if not null

  EXPECT_TRUE(velocity_response->success);
  EXPECT_NEAR(velocity_response->velocity, 0, velocity_margin);
  EXPECT_EQ(velocity_response->message, "Velocity retrieved successfully.");
}

/**
 * @brief Test scenario 7B: reject velocity CLI input containing parameters.
 *
 * Runs the velocity command with an unexpected argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocityWithParameters) {
  expect_cli_parameter_error(
      "velocity x\n", "Velocity", "Info: Getting the velocity of the hand.",
      "Invalid number of parameters for command Velocity. Expected: 0, "
      "Received: 1");
}

/**
 * @brief Test scenario 7C: reject velocity queries outside the valid state.
 *
 * Queries velocity before initialization and verifies state-machine rejection.
 */
TEST_F(HLDQBSoftHandTest, TestGetVelocityInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    return tester_node_->send_get_velocity_request(
        std::make_shared<GetVelocity::Request>());
  });
}

/**
 * @brief Test scenario 8A: execute emergency stop successfully.
 *
 * Initializes the hand, starts a closure command, and verifies that the
 * emergency-stop service returns success.
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopSuccess) {
  initialize_hand();
  std::shared_ptr<SetClosure::Response> response;
  set_closure(50.0, 62.5, 12.5, response);

  auto stop_request = std::make_shared<EmergencyStop::Request>();

  auto stop_send_request =
      tester_node_->send_emergency_stop_request(stop_request);
  auto stop_result_code =
      executor_.spin_until_future_complete(stop_send_request, 5s);

  ASSERT_EQ(stop_result_code,
            rclcpp::FutureReturnCode::SUCCESS);  // checks if call is succesfull
  auto stop_response = stop_send_request.get();
  ASSERT_NE(stop_response, nullptr);  // checks if not null

  EXPECT_TRUE(response->success);
  EXPECT_EQ(stop_response->message, "Emergency stop executed successfully.");
}

/**
 * @brief Test scenario 8B: reject stop CLI input containing parameters.
 *
 * Runs the stop command with an unexpected argument and verifies the
 * parameter-count diagnostic.
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopWithParameters) {
  expect_cli_parameter_error(
      "stop x\n", "Stop", "Info: Executing emergency stop on the hand.",
      "Invalid number of parameters for command Stop. Expected: 0, Received: "
      "1");
}

/**
 * @brief Test scenario 8C: reject emergency stop outside the valid state.
 *
 * Sends an emergency-stop request before initialization and verifies
 * state-machine rejection.
 */
TEST_F(HLDQBSoftHandTest, TestEmergencyStopInWrongState) {
  expect_event_not_possible_in_current_state([this]() {
    return tester_node_->send_emergency_stop_request(
        std::make_shared<EmergencyStop::Request>());
  });
}
