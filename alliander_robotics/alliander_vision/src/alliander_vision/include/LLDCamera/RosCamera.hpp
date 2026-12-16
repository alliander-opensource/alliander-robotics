// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include <cstdint>
#include <optional>
#include <string>

#include "LLDCamera/ICamera.hpp"

class RosCamera final : public ICamera {
 public:
  void set_color(const sensor_msgs::msg::Image::ConstSharedPtr& message);
  void set_depth(const sensor_msgs::msg::Image::ConstSharedPtr& message);
  void set_camera_info(
      const sensor_msgs::msg::CameraInfo::ConstSharedPtr& message);

  bool get_frame(cv::Mat& frame) override;
  std::optional<float> get_distance(const cv::Point2f& pixel) const override;
  std::optional<cv::Point3f> get_position(
      const cv::Point2f& pixel) const override;

  std::uint64_t frame_sequence() const;

 private:
  cv::Mat color_;
  cv::Mat depth_;
  std::string depth_encoding_;
  double focal_x_ = 0.0;
  double focal_y_ = 0.0;
  double center_x_ = 0.0;
  double center_y_ = 0.0;
  std::uint64_t frame_sequence_ = 0;
};
