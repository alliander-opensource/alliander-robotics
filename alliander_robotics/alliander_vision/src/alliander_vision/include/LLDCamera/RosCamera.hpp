// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <mutex>
#include <opencv2/core.hpp>
#include <optional>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <string>

#include "LLDCamera/ICamera.hpp"

/**
 * @brief ROS implementation of the ICamera interface.
 *
 * This class provides an implementation of the ICamera interface that uses
 * ROS messages to receive color and depth frames, as well as camera intrinsic
 * parameters. It is designed to work with a ROS node that subscribes to the
 * appropriate topics for color images, depth images, and camera info.
 */
class RosCamera final : public ICamera {
 public:
  /**
   * @brief Set the latest color frame from a ROS message.
   * @param message The ROS message containing the color frame.
   */
  void set_color(const sensor_msgs::msg::Image::ConstSharedPtr& message);

  /**
   * @brief Set the latest depth frame from a ROS message.
   * @param message The ROS message containing the depth frame.
   */
  void set_depth(const sensor_msgs::msg::Image::ConstSharedPtr& message);

  /**
   * @brief Set the camera intrinsic parameters from a ROS message.
   * @param message The ROS message containing the camera intrinsic parameters.
   */
  void set_camera_info(
      const sensor_msgs::msg::CameraInfo::ConstSharedPtr& message);

  /**
   * @brief Get the latest color frame.
   * @param frame Will be filled with the latest color frame.
   * @return false if no frame was available.
   */
  bool get_frame(cv::Mat& frame) override;

  /**
   * @brief Get the distance to the object at the given pixel.
   * @param pixel The pixel to get the distance for.
   * @return The distance to the object at the given pixel, or std::nullopt
   * if the distance could not be determined.
   */
  std::optional<float> get_distance(const cv::Point2f& pixel) const override;

  /**
   * @brief Get the 3D position of the object at the given pixel.
   * @param pixel The pixel to get the position for.
   * @return The 3D position of the object at the given pixel, or std::nullopt
   * if the position could not be determined.
   */
  std::optional<cv::Point3f> get_position(
      const cv::Point2f& pixel) const override;

  /**
   * @brief Get the sequence number of the latest frame.
   * @return The sequence number of the latest frame.
   */
  std::uint64_t frame_sequence() const;

 private:
  /**
   * @brief Get the distance to the object at the given pixel without locking.
   * @param pixel The pixel to get the distance for.
   * @return The distance to the object at the given pixel, or std::nullopt
   * if the distance could not be determined.
   */
  std::optional<float> get_distance_unlocked(const cv::Point2f& pixel) const;

  /**
   * @brief Get the 3D position of the object at the given pixel without
   * locking.
   * @param pixel The pixel to get the position for.
   * @return The 3D position of the object at the given pixel, or std::nullopt
   * if the position could not be determined.
   */
  mutable std::mutex mutex_;

  /**
   * @brief The latest color frame.
   */
  cv::Mat color_;

  /**
   * @brief The latest depth frame.
   */
  cv::Mat depth_;

  /**
   * @brief The encoding of the depth frame.
   */
  std::string depth_encoding_;
  /**
   * @brief The focal length in the x direction.
   */
  double focal_x_ = 0.0;
  /**
   * @brief The focal length in the y direction.
   */
  double focal_y_ = 0.0;
  /**
   * @brief The x coordinate of the principal point.
   */
  double center_x_ = 0.0;
  /**
   * @brief The y coordinate of the principal point.
   */
  double center_y_ = 0.0;
  /**
   * @brief The sequence number of the latest frame.
   */
  std::uint64_t frame_sequence_ = 0;
};
