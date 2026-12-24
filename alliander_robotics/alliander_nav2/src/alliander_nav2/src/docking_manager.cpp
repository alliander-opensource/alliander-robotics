// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_broadcaster.h>
#include <tf2_ros/transform_listener.h>

#include <alliander_interfaces/action/trigger_action.hpp>
#include <rclcpp/executors.hpp>
#include <rclcpp/node.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <rclcpp_action/types.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/dock_robot.hpp"
#include "nav2_msgs/action/undock_robot.hpp"

using alliander_interfaces::action::TriggerAction;
using geometry_msgs::msg::PoseStamped;
using nav2_msgs::action::DockRobot;
using nav2_msgs::action::UndockRobot;

template <typename ClientAction>
using ClientGoalHandle = rclcpp_action::ClientGoalHandle<ClientAction>;
using ServerGoalHandle = rclcpp_action::ServerGoalHandle<TriggerAction>;

/**
 * @brief Manager for docking and undocking using a trigger action.
 *
 * A frame called 'dock' should exist in the TF tree representing the docking
 * location. This manager transforms that dock pose into the 'map' frame and
 * calls the Nav2 action server.
 */
class DockingManager : public rclcpp::Node {
 public:
  DockingManager() : Node("docking_manager") {
    // Initialize TF2:
    tf_buffer = std::make_shared<tf2_ros::Buffer>(this->get_clock());
    tf_listener = std::make_shared<tf2_ros::TransformListener>(*tf_buffer);

    // Define action clients:
    this->docking_client =
        rclcpp_action::create_client<DockRobot>(this, "dock_robot");
    this->undocking_client =
        rclcpp_action::create_client<UndockRobot>(this, "undock_robot");

    // Define action servers:
    auto handle_goal = [this](auto uuid, auto goal) {
      return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    };
    auto handle_cancel = [this](auto server_goal_handle) {
      RCLCPP_INFO(this->get_logger(), "Received request to cancel goal.");
      return rclcpp_action::CancelResponse::ACCEPT;
    };
    auto handle_accepted_dock = [this](auto server_goal_handle) {
      this->dock(server_goal_handle);
    };
    auto handle_accepted_undock = [this](auto server_goal_handle) {
      this->undock(server_goal_handle);
    };
    this->docking_server = rclcpp_action::create_server<TriggerAction>(
        this, "~/dock_robot", handle_goal, handle_cancel, handle_accepted_dock);
    this->undocking_server = rclcpp_action::create_server<TriggerAction>(
        this, "~/undock_robot", handle_goal, handle_cancel,
        handle_accepted_undock);
  }

 private:
  /// TF2 buffer
  std::shared_ptr<tf2_ros::Buffer> tf_buffer;
  /// TF2 listener
  std::shared_ptr<tf2_ros::TransformListener> tf_listener;

  /// Client for the Nav2 docking server
  rclcpp_action::Client<DockRobot>::SharedPtr docking_client;
  /// Client for the Nav2 undocking server
  rclcpp_action::Client<UndockRobot>::SharedPtr undocking_client;

  /// Server to dock the robot using a TriggerAction
  rclcpp_action::Server<TriggerAction>::SharedPtr docking_server;
  /// Server for undocking the robot using a TriggerAction
  rclcpp_action::Server<TriggerAction>::SharedPtr undocking_server;

  /// Mapping of dock robot feedback states to human-readable strings
  std::map<uint16_t, std::string> dock_states{
      {DockRobot::Feedback::NONE, "NONE"},
      {DockRobot::Feedback::NAV_TO_STAGING_POSE, "NAV_TO_STAGING_POSE"},
      {DockRobot::Feedback::INITIAL_PERCEPTION, "INITIAL_PERCEPTION"},
      {DockRobot::Feedback::CONTROLLING, "CONTROLLING"},
      {DockRobot::Feedback::WAIT_FOR_CHARGE, "WAIT_FOR_CHARGE"},
      {DockRobot::Feedback::RETRY, "RETRY"}};

  /**
   * @brief Callback on the goal response from the Nav2 action server.
   * @param server_goal_handle Shared pointer to the server goal handle.
   * @param client_goal_handle Shared pointer to the client goal handle.
   */
  template <typename ClientAction>
  void goal_response_callback(
      std::shared_ptr<ServerGoalHandle> server_goal_handle,
      typename std::shared_ptr<ClientGoalHandle<ClientAction>>
          client_goal_handle) {
    if (!client_goal_handle) {
      auto result = std::make_shared<TriggerAction::Result>();
      result->success = false;
      result->message = "Goal was rejected.";
      RCLCPP_ERROR(this->get_logger(), "%s", result->message.c_str());
      server_goal_handle->abort(result);
      return;
    }
    RCLCPP_INFO(this->get_logger(), "Goal was accepted.");
  };

  /**
   * @brief Callback on the result of the Nav2 action server.
   * @param server_goal_handle Shared pointer to the server goal handle.
   * @param client_result Wrapped result from the Nav2 action server.
   */
  template <typename ClientAction>
  void result_callback(
      std::shared_ptr<ServerGoalHandle> server_goal_handle,
      typename ClientGoalHandle<ClientAction>::WrappedResult client_result) {
    auto result = std::make_shared<TriggerAction::Result>();
    result->success = client_result.result->success;
    result->message = client_result.result->error_msg;

    if (result->success) {
      RCLCPP_INFO(this->get_logger(), "Succeeded.");
      server_goal_handle->succeed(result);
    } else {
      RCLCPP_ERROR(this->get_logger(), "Failed: %s", result->message.c_str());
      server_goal_handle->abort(result);
    }
  }

  /**
   * @brief The docking procedure for the robot.
   * @param server_goal_handle Shared pointer to the server goal handle.
   */
  void dock(std::shared_ptr<ServerGoalHandle> server_goal_handle) {
    rclcpp_action::Client<DockRobot>::SendGoalOptions options;
    auto result = std::make_shared<TriggerAction::Result>();
    result->success = false;

    // Define callback on goal response:
    options.goal_response_callback = [this, server_goal_handle](
                                         auto client_goal_handle) {
      goal_response_callback<DockRobot>(server_goal_handle, client_goal_handle);
    };

    // Define callback on feedback:
    int state = 0;
    options.feedback_callback = [this, server_goal_handle, &state](
                                    auto client_goal_handle,
                                    auto client_feedback) {
      if (state != client_feedback->state) {
        state = client_feedback->state;
        auto feedback = std::make_shared<TriggerAction::Feedback>();
        feedback->status = "Docking state changed to: " + dock_states[state];
        RCLCPP_INFO(this->get_logger(), "%s", feedback->status.c_str());
        server_goal_handle->publish_feedback(feedback);
      }
    };

    // Define callback on result:
    options.result_callback = [this, server_goal_handle](auto client_result) {
      result_callback<DockRobot>(server_goal_handle, client_result);
    };

    // Prepare goal for docking action:
    DockRobot::Goal goal;
    goal.use_dock_id = false;
    goal.dock_type = "charging_dock";
    try {
      goal.dock_pose = pose_in_map();
    } catch (const tf2::TransformException& ex) {
      result->message = "Dock frame is not available.";
      RCLCPP_ERROR(this->get_logger(), "%s", result->message.c_str());
      server_goal_handle->abort(result);
      return;
    }

    // Call Nav2's docking action server if available:
    if (!docking_client->wait_for_action_server(std::chrono::seconds(3))) {
      result->message = "Docking action server not available.";
      RCLCPP_ERROR(this->get_logger(), "%s", result->message.c_str());
      server_goal_handle->abort(result);
      return;
    }
    docking_client->async_send_goal(goal, options);
  }

  /**
   * @brief The undocking procedure for the robot.
   * @param server_goal_handle Shared pointer to the server goal handle.
   */
  void undock(std::shared_ptr<ServerGoalHandle> server_goal_handle) {
    rclcpp_action::Client<UndockRobot>::SendGoalOptions options;
    auto result = std::make_shared<TriggerAction::Result>();
    result->success = false;

    // Define callback on goal response:
    options.goal_response_callback =
        [this, server_goal_handle](auto client_goal_handle) {
          goal_response_callback<UndockRobot>(server_goal_handle,
                                              client_goal_handle);
        };

    // Define callback on result:
    options.result_callback = [this, server_goal_handle](auto client_result) {
      result_callback<UndockRobot>(server_goal_handle, client_result);
    };

    // Prepare goal for docking action:
    UndockRobot::Goal goal;
    goal.dock_type = "charging_dock";

    // Call Nav2's docking action server if available:
    if (!undocking_client->wait_for_action_server(std::chrono::seconds(3))) {
      result->message = "Undocking action server not available.";
      RCLCPP_ERROR(this->get_logger(), "%s", result->message.c_str());
      server_goal_handle->abort(result);
      return;
    }
    undocking_client->async_send_goal(goal, options);
  }

  /**
   * @brief Get the pose of the dock in the map frame.
   * @return The pose of the dock in the map frame.
   */
  PoseStamped pose_in_map() {
    PoseStamped pose_in;
    pose_in.header.frame_id = "dock";
    auto pose_out = tf_buffer->transform(pose_in, "map");
    return pose_out;
  }
};

int main(int argc, char* argv[]) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<DockingManager>());
  rclcpp::shutdown();
  return 0;
}
