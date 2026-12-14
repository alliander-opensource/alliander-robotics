// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <tf2_ros/buffer.h>
#include <tf2_ros/static_transform_broadcaster.h>
#include <tf2_ros/transform_listener.h>

#include <geometry_msgs/msg/pose_stamped.hpp>
#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <vision_interfaces/srv/get_position_of_object.hpp>

#include "DebugWindows/DebugWindows.hpp"
#include "HumanDetection.hpp"
#include "LLDCamera/ICamera.hpp"
#include "ObjectDetectionFactory.hpp"
#include "ObjectFinder.hpp"
#include "ScrewdriverDetector.hpp"

/**
 * @brief Coordinates camera input, object detection, and ROS2 position
 * services.
 */
class Detector {
 public:
  /**
   * @brief Set up the ROS 2 detector and its camera and detection services.
   *
   * @param debug_enabled Whether to create the OpenCV tuning and visualization
   * windows.
   */
  explicit Detector(bool debug_enabled);

  /**
   * @brief run the application, if debug is enabled, debug windows will be
   * shown.
   *
   * @return exit code
   */
  std::int32_t run();

 private:
  /**
   * @brief Calculate the orientation of the screwdriver grasp based on the
   * handle and tip positions.
   *
   * @param handle Position of the screwdriver handle in base coordinates.
   * @param tip Position of the screwdriver tip in base coordinates.
   * @return Optional quaternion representing the grasp orientation, or
   * std::nullopt if the orientation cannot be determined.
   */
  std::optional<tf2::Quaternion> screwdriver_grasp_orientation(
      const tf2::Vector3& handle, const tf2::Vector3& tip);

  /**
   * @brief Initialize the ROS2 node, publishers and TF2.
   *
   * @return true if initialization was successful, false otherwise.
   */
  bool initialize_camera();

  /**
   * @brief handle the get_position_of_object service request and response.
   *
   * @param request send by the client, containing the object name to detect.
   * @param response send to the client, containing the position of the detected
   * object in the base frame.
   */
  void handle_get_position(
      std::shared_ptr<vision_interfaces::srv::GetPositionOfObject::Request>
          request,
      std::shared_ptr<vision_interfaces::srv::GetPositionOfObject::Response>
          response);

  /** @brief ROS2 node used by this detector. */
  rclcpp::Node::SharedPtr node_;
  /** @brief Executor that dispatches the node's callbacks. */
  rclcpp::executors::SingleThreadedExecutor executor_;
  /** @brief Service that returns the position of a requested object. */
  rclcpp::Service<vision_interfaces::srv::GetPositionOfObject>::SharedPtr
      get_position_service_;
  /** @brief Publisher for the detected object's camera-frame pose. */
  rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr
      camera_pose_publisher_;
  /** @brief Buffer containing the available coordinate transforms. */
  std::unique_ptr<tf2_ros::Buffer> tf_buffer_;
  /** @brief Listener that populates the transform buffer. */
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
  /** @brief Broadcaster for the static camera transform. */
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> static_tf_broadcaster_;

  /** @brief Pipeline that finds requested objects in camera frames. */
  std::unique_ptr<ObjectFinder<DetectorOutput, DetectorParams>> object_finder_;
  /** @brief Parameters used by the selected object-detection pipeline. */
  DetectorParams params_;
  /** @brief Camera that supplies image and depth data. */
  std::unique_ptr<ICamera> camera_;
  /** @brief Factory for creating the requested object detector. */
  ObjectDetectionFactory object_detection_factory_;
  /** @brief Object detector for human motion. */
  std::unique_ptr<IObjectDetection> object_detection_;
  /** @brief Human-motion detector used to provide detected regions. */
  HumanDetection human_detector_;
  /** @brief Optional visualization and tuning interface. */
  std::unique_ptr<debug_windows::Controller> debug_windows_;

  /** @brief Whether the active camera provides depth information. */
  bool use_depth_ = false;
  /** @brief Name of the robot base coordinate frame. */
  std::string base_frame_;
  /** @brief Name assigned to the camera's optical coordinate frame. */
  std::string camera_frame_ = "detector_camera_optical_frame";
};
