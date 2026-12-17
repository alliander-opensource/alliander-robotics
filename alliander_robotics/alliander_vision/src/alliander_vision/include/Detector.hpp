// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <tf2_ros/buffer.h>
#include <tf2_ros/transform_listener.h>

#include <alliander_interfaces/srv/get_position_of_object.hpp>
#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "DebugWindows/DebugWindows.hpp"
#include "HumanDetection.hpp"
#include "LLDCamera/RosCamera.hpp"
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
   * @brief handle the get_position_of_object service request and response.
   *
   * @param request send by the client, containing the object name to detect.
   * @param response send to the client, containing the position of the detected
   * object in the base frame.
   */
  void handle_get_position(
      std::shared_ptr<alliander_interfaces::srv::GetPositionOfObject::Request>
          request,
      std::shared_ptr<alliander_interfaces::srv::GetPositionOfObject::Response>
          response);

  /** @brief ROS2 node used by this detector. */
  rclcpp::Node::SharedPtr node_;
  /** @brief Executor that dispatches the node's callbacks. */
  rclcpp::executors::SingleThreadedExecutor executor_;
  /** @brief Service that returns the position of a requested object. */
  rclcpp::Service<alliander_interfaces::srv::GetPositionOfObject>::SharedPtr
      get_position_service_;
  /** @brief Color images from the RealSense camera. */
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr color_subscription_;
  /** @brief Aligned depth images from the RealSense camera. */
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr depth_subscription_;
  /** @brief Intrinsics for the color camera. */
  rclcpp::Subscription<sensor_msgs::msg::CameraInfo>::SharedPtr
      camera_info_subscription_;
  /** @brief Buffer containing the available coordinate transforms. */
  std::unique_ptr<tf2_ros::Buffer> tf_buffer_;
  /** @brief Listener that populates the transform buffer. */
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
  /** @brief Pipeline that finds requested objects in camera frames. */
  std::unique_ptr<ObjectFinder<DetectorOutput, DetectorParams>> object_finder_;
  /** @brief Parameters used by the selected object-detection pipeline. */
  DetectorParams params_;
  /** @brief Latest camera images and their camera model. */
  std::shared_ptr<RosCamera> camera_;
  /** @brief Factory for creating the requested object detector. */
  ObjectDetectionFactory object_detection_factory_;
  /** @brief Human-motion detector used to provide detected regions. */
  HumanDetection human_detector_;
  /** @brief Separate motion history for debug visualization. */
  HumanDetection debug_human_detector_;
  /** @brief Optional visualization and tuning interface. */
  std::unique_ptr<debug_windows::Controller> debug_windows_;

  /** @brief Name of the robot base coordinate frame. */
  std::string base_frame_;
  /** @brief Camera optical frame provided by the robot's TF tree. */
  std::string camera_frame_;
};
