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
#include <geometry_msgs/msg/point_stamped.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <optional>
#include <stdexcept>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <thread>

#include "LLDCamera/CameraSource.hpp"
#include "LLDCamera/RealSenseCamera.hpp"

Detector::Detector(bool debug_enabled)
    : node_(std::make_shared<rclcpp::Node>("screwdriver_detection")),
      object_detection_factory_(params_) {
  object_finder_ = std::make_unique<ScrewdriverDetector>();
  object_detection_ = nullptr,
  get_position_service_ = node_->create_service<
      vision_interfaces::srv::GetPositionOfObject>(
      "get_position_of_object",
      [this](
          const std::shared_ptr<
              vision_interfaces::srv::GetPositionOfObject::Request>
              request,
          std::shared_ptr<vision_interfaces::srv::GetPositionOfObject::Response>
              response) { handle_get_position(request, response); });
  node_->declare_parameter<std::string>("base_frame", "base");
  node_->declare_parameter<std::string>("tcp_frame", "fer_hand_tcp");
  node_->declare_parameter<double>("camera_offset_x", -0.07);
  node_->declare_parameter<double>("camera_offset_y", 0.08);
  node_->declare_parameter<double>("camera_offset_z", -0.11);
  node_->declare_parameter<double>("camera_roll_deg", 0.0);
  node_->declare_parameter<double>("camera_pitch_deg", 0.0);
  node_->declare_parameter<double>("camera_yaw_deg", 225.0);
  node_->declare_parameter<double>("screwdriver_grasp_offset", 0.04);

  base_frame_ = node_->get_parameter("base_frame").as_string();
  const std::string tcp_frame = node_->get_parameter("tcp_frame").as_string();

  tf_buffer_ = std::make_unique<tf2_ros::Buffer>(node_->get_clock());
  tf_listener_ =
      std::make_shared<tf2_ros::TransformListener>(*tf_buffer_, node_);
  static_tf_broadcaster_ =
      std::make_shared<tf2_ros::StaticTransformBroadcaster>(node_);

  geometry_msgs::msg::TransformStamped tcp_to_camera;
  tcp_to_camera.header.stamp = node_->now();
  tcp_to_camera.header.frame_id = tcp_frame;
  tcp_to_camera.child_frame_id = camera_frame_;
  tcp_to_camera.transform.translation.x =
      node_->get_parameter("camera_offset_x").as_double();
  tcp_to_camera.transform.translation.y =
      node_->get_parameter("camera_offset_y").as_double();
  tcp_to_camera.transform.translation.z =
      node_->get_parameter("camera_offset_z").as_double();

  const double to_radians = std::acos(-1.0) / 180.0;
  tf2::Quaternion mount_rotation;
  mount_rotation.setRPY(
      node_->get_parameter("camera_roll_deg").as_double() * to_radians,
      node_->get_parameter("camera_pitch_deg").as_double() * to_radians,
      node_->get_parameter("camera_yaw_deg").as_double() * to_radians);
  tcp_to_camera.transform.rotation.x = mount_rotation.x();
  tcp_to_camera.transform.rotation.y = mount_rotation.y();
  tcp_to_camera.transform.rotation.z = mount_rotation.z();
  tcp_to_camera.transform.rotation.w = mount_rotation.w();
  static_tf_broadcaster_->sendTransform(tcp_to_camera);
  RCLCPP_DEBUG(
      node_->get_logger(),
      "Camera mount %s -> %s: translation=(%.3f, %.3f, %.3f) m, "
      "rotation=(%.3f, %.3f, %.3f, %.3f)",
      tcp_frame.c_str(), camera_frame_.c_str(),
      tcp_to_camera.transform.translation.x,
      tcp_to_camera.transform.translation.y,
      tcp_to_camera.transform.translation.z, tcp_to_camera.transform.rotation.x,
      tcp_to_camera.transform.rotation.y, tcp_to_camera.transform.rotation.z,
      tcp_to_camera.transform.rotation.w);

  camera_pose_publisher_ =
      node_->create_publisher<geometry_msgs::msg::PoseStamped>("camera_pose",
                                                               10);

  executor_.add_node(node_);

  if (debug_enabled) {
    debug_windows_ = std::make_unique<debug_windows::Controller>(params_);
  }
}

bool Detector::initialize_camera() {
  try {
    std::unique_ptr<RealSenseCamera> camera =
        std::make_unique<RealSenseCamera>();
    camera->open();
    camera_ = std::move(camera);
    use_depth_ = true;
    RCLCPP_INFO(node_->get_logger(), "Using RealSense color and depth streams");
    return true;
  } catch (const rs2::error& error) {
    RCLCPP_WARN(node_->get_logger(),
                "RealSense depth unavailable (%s); trying camera device 6",
                error.what());
  }

  std::unique_ptr<CameraSource> camera = std::make_unique<CameraSource>(6);
  if (!camera->is_opened()) {
    RCLCPP_ERROR(node_->get_logger(), "Camera device 6 could not be opened");
    return false;
  }
  camera_ = std::move(camera);
  use_depth_ = false;
  RCLCPP_WARN(
      node_->get_logger(),
      "Using camera device 6 without depth; 3D screwdriver XYZ is unavailable");
  return true;
}

void Detector::handle_get_position(
    const std::shared_ptr<vision_interfaces::srv::GetPositionOfObject::Request>
        request,
    std::shared_ptr<vision_interfaces::srv::GetPositionOfObject::Response>
        response) {
  response->success = false;
  response->message.clear();
  response->x = 0.0;
  response->y = 0.0;
  response->z = 0.0;
  response->roll = 0.0;
  response->pitch = 0.0;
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
  try {
    camera_result = detector->find_object(*camera_);
  } catch (const rs2::error& error) {
    response->message = "Camera error while detecting " + request->object_name +
                        ": " + error.what();
    RCLCPP_ERROR(node_->get_logger(), "%s", response->message.c_str());
    return;
  }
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
    response->message = "Could not transform detected " + request->object_name +
                        " into " + base_frame_ + ": " + error.what();
    RCLCPP_WARN(node_->get_logger(), "%s", response->message.c_str());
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

    tf2::Matrix3x3(*orientation)
        .getRPY(response->roll, response->pitch, response->yaw);
  }

  response->success = true;
  response->message = "Detected " + request->object_name + " in " + base_frame_;
  response->x = base_point.point.x;
  response->y = base_point.point.y;
  response->z = base_point.point.z;
}

std::int32_t Detector::run() {
  if (!initialize_camera()) {
    return 1;
  }

  cv::Mat frame;
  while (rclcpp::ok()) {
    executor_.spin_some();

    bool frame_available;
    try {
      frame_available = camera_->get_frame(frame);
    } catch (const rs2::error& error) {
      RCLCPP_ERROR(node_->get_logger(), "Could not read camera frame: %s",
                   error.what());
      return 1;
    }
    if (frame_available) {
      const std::vector<cv::Rect> moving_regions =
          human_detector_.detect(frame);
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

  tf2::Quaternion yaw_adjustment;

  constexpr double YAW_ADJUSTMENT_DEGREES = 100.0;
  yaw_adjustment.setRPY(0.0, 0.0, YAW_ADJUSTMENT_DEGREES * M_PI / 180.0);
  orientation = yaw_adjustment * orientation;  // rotate in the base frame
  orientation.normalize();

  rotation.getRotation(orientation);
  orientation.normalize();
  return orientation;
}
