// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "Detector.hpp"

#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Vector3.h>
#include <tf2/time.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cv_bridge/cv_bridge.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <optional>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <stdexcept>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <thread>

Detector::Detector(bool debug_enabled)
    : node_(std::make_shared<rclcpp::Node>("screwdriver_detection")),
      camera_(std::make_shared<RosCamera>()),
      object_detection_factory_(params_) {
  object_finder_ = std::make_unique<ScrewdriverDetector>();
  get_position_service_ =
      node_->create_service<alliander_interfaces::srv::GetPositionOfObject>(
          "get_position_of_object",
          [this](const std::shared_ptr<
                     alliander_interfaces::srv::GetPositionOfObject::Request>
                     request,
                 std::shared_ptr<
                     alliander_interfaces::srv::GetPositionOfObject::Response>
                     response) {
            try {
              handle_get_position(request, response);
            } catch (const std::exception& error) {
              response->success = false;
              response->message =
                  "Detection failed: " + std::string(error.what());
              RCLCPP_ERROR(node_->get_logger(), "%s",
                           response->message.c_str());
            }
          });
  node_->declare_parameter<std::string>("base_frame", "base");
  node_->declare_parameter<std::string>("camera_frame",
                                        "arm_color_optical_frame");
  node_->declare_parameter<double>("screwdriver_grasp_offset", 0.04);

  base_frame_ = node_->get_parameter("base_frame").as_string();
  camera_frame_ = node_->get_parameter("camera_frame").as_string();

  tf_buffer_ = std::make_unique<tf2_ros::Buffer>(node_->get_clock());
  tf_listener_ =
      std::make_shared<tf2_ros::TransformListener>(*tf_buffer_, node_);

  color_subscription_ = node_->create_subscription<sensor_msgs::msg::Image>(
      "color/image", rclcpp::SensorDataQoS(),
      [this](const sensor_msgs::msg::Image::ConstSharedPtr& message) {
        try {
          camera_->set_color(message);
        } catch (const cv_bridge::Exception& error) {
          RCLCPP_ERROR(node_->get_logger(), "Could not convert color image: %s",
                       error.what());
        }
      });
  depth_subscription_ = node_->create_subscription<sensor_msgs::msg::Image>(
      "depth/image", rclcpp::SensorDataQoS(),
      [this](const sensor_msgs::msg::Image::ConstSharedPtr& message) {
        try {
          camera_->set_depth(message);
        } catch (const cv_bridge::Exception& error) {
          RCLCPP_ERROR(node_->get_logger(), "Could not convert depth image: %s",
                       error.what());
        } catch (const std::invalid_argument& error) {
          RCLCPP_ERROR(node_->get_logger(), "%s", error.what());
        }
      });
  camera_info_subscription_ =
      node_->create_subscription<sensor_msgs::msg::CameraInfo>(
          "color/camera_info", rclcpp::SensorDataQoS(),
          [this](const sensor_msgs::msg::CameraInfo::ConstSharedPtr& message) {
            camera_->set_camera_info(message);
          });

  executor_.add_node(node_);

  if (debug_enabled) {
    debug_windows_ = std::make_unique<debug_windows::Controller>(params_);
  }
}

void Detector::handle_get_position(
    const std::shared_ptr<
        alliander_interfaces::srv::GetPositionOfObject::Request>
        request,
    std::shared_ptr<alliander_interfaces::srv::GetPositionOfObject::Response>
        response) {
  response->success = false;
  response->message.clear();
  response->x = 0.0;
  response->y = 0.0;
  response->z = 0.0;
  response->yaw = 0.0;

  std::unique_ptr<IObjectDetection> owned_detector;
  IObjectDetection* detector = nullptr;
  if (request->object_name == "human") {
    detector = &human_detector_;
  } else {
    owned_detector =
        object_detection_factory_.create_detection(request->object_name);
    detector = owned_detector.get();
  }
  if (!detector) {
    response->message = "Unsupported object: " + request->object_name;
    return;
  }

  std::optional<ObjectDetectionResult> camera_result;
  camera_result = detector->find_object(*camera_);
  if (!camera_result) {
    response->message = "No position found for " + request->object_name;
    return;
  }

  const auto make_camera_point = [this](const cv::Point3f& point) {
    geometry_msgs::msg::PointStamped stamped;
    stamped.header.stamp = node_->now();
    stamped.header.frame_id = camera_frame_;
    stamped.point.x = point.x;
    stamped.point.y = point.y;
    stamped.point.z = point.z;
    return stamped;
  };

  geometry_msgs::msg::TransformStamped transform_stamped;
  try {
    transform_stamped = tf_buffer_->lookupTransform(base_frame_, camera_frame_,
                                                    tf2::TimePointZero,
                                                    tf2::durationFromSec(0.1));
  } catch (const tf2::TransformException& error) {
    response->success = true;
    response->message =
        "Detected " + request->object_name + " without " + base_frame_;
    response->x = camera_result.value().position.x;
    response->y = camera_result.value().position.y;
    response->z = camera_result.value().position.z;
    return;
  }

  geometry_msgs::msg::PointStamped base_point;
  tf2::doTransform(make_camera_point(camera_result->position), base_point,
                   transform_stamped);

  if (camera_result->orientation_reference) {
    geometry_msgs::msg::PointStamped base_reference;
    tf2::doTransform(make_camera_point(*camera_result->orientation_reference),
                     base_reference, transform_stamped);
    const auto orientation = screwdriver_grasp_orientation(
        tf2::Vector3(base_point.point.x, base_point.point.y,
                     base_point.point.z),
        tf2::Vector3(base_reference.point.x, base_reference.point.y,
                     base_reference.point.z));
    if (!orientation) {
      response->message = "Could not determine screwdriver grasp orientation";
      return;
    }

    tf2Scalar roll;
    tf2Scalar pitch;
    tf2::Matrix3x3(*orientation).getRPY(roll, pitch, response->yaw);
  }

  response->success = true;
  response->message = "Detected " + request->object_name + " in " + base_frame_;
  response->x = base_point.point.x;
  response->y = base_point.point.y;
  response->z = base_point.point.z;
}

std::int32_t Detector::run() {
  std::thread executor_thread([this] { executor_.spin(); });
  std::uint64_t last_processed_frame = 0;
  cv::Mat frame;
  RCLCPP_INFO(node_->get_logger(), "Waiting for RealSense camera images");
  try {
    while (rclcpp::ok()) {
      if (camera_->get_frame(frame) &&
          camera_->frame_sequence() != last_processed_frame) {
        last_processed_frame = camera_->frame_sequence();
        const std::vector<cv::Rect> moving_regions =
            debug_human_detector_.detect(frame);
        if (debug_windows_) {
          const DetectorOutput output = object_finder_->find(frame, params_);
          debug_windows_->show_output(frame, output);
          debug_windows_->show_human_detections(frame, moving_regions);
        }
      }

      if (debug_windows_) {
        const std::int32_t key = debug_windows_->wait_key();
        if (key == 'q' || key == 27) {
          break;
        }
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
    }
  } catch (...) {
    executor_.cancel();
    executor_thread.join();
    throw;
  }

  executor_.cancel();
  executor_thread.join();
  return 0;
}

std::optional<tf2::Quaternion> Detector::screwdriver_grasp_orientation(
    const tf2::Vector3& handle, const tf2::Vector3& tip) {
  tf2::Vector3 x_axis = tip - handle;
  x_axis.normalize();

  // Match the existing downward-facing grasp convention while aligning the
  // hand's local X axis with the screwdriver shaft.
  tf2::Vector3 z_axis(0.0, 0.0, -1.0);
  z_axis -= x_axis * z_axis.dot(x_axis);
  if (z_axis.length2() < 1.0e-8) {
    z_axis = tf2::Vector3(0.0, 0.0, 0.0);
    z_axis -= x_axis * z_axis.dot(x_axis);
  }
  z_axis.normalize();

  tf2::Vector3 y_axis = z_axis.cross(x_axis);
  y_axis.normalize();
  z_axis = x_axis.cross(y_axis);
  z_axis.normalize();

  tf2::Matrix3x3 rotation(x_axis.x(), y_axis.x(), z_axis.x(), x_axis.y(),
                          y_axis.y(), z_axis.y(), x_axis.z(), y_axis.z(),
                          z_axis.z());
  tf2::Quaternion orientation;

  rotation.getRotation(orientation);
  orientation.normalize();
  return orientation;
}
