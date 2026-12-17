// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "LLDCamera/RosCamera.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cv_bridge/cv_bridge.hpp>
#include <sensor_msgs/image_encodings.hpp>
#include <stdexcept>
#include <vector>

void RosCamera::set_color(
    const sensor_msgs::msg::Image::ConstSharedPtr& message) {
  cv::Mat color =
      cv_bridge::toCvCopy(message, sensor_msgs::image_encodings::BGR8)->image;
  std::lock_guard<std::mutex> lock(mutex_);
  color_ = std::move(color);
  ++frame_sequence_;
}

void RosCamera::set_depth(
    const sensor_msgs::msg::Image::ConstSharedPtr& message) {
  if (message->encoding != sensor_msgs::image_encodings::TYPE_16UC1 &&
      message->encoding != sensor_msgs::image_encodings::TYPE_32FC1) {
    throw std::invalid_argument("Unsupported depth image encoding: " +
                                message->encoding);
  }

  cv::Mat depth = cv_bridge::toCvCopy(message)->image;
  std::lock_guard<std::mutex> lock(mutex_);
  depth_ = std::move(depth);
  depth_encoding_ = message->encoding;
}

void RosCamera::set_camera_info(
    const sensor_msgs::msg::CameraInfo::ConstSharedPtr& message) {
  std::lock_guard<std::mutex> lock(mutex_);
  focal_x_ = message->k[0];
  focal_y_ = message->k[4];
  center_x_ = message->k[2];
  center_y_ = message->k[5];
}

bool RosCamera::get_frame(cv::Mat& frame) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (color_.empty()) {
    return false;
  }
  frame = color_;
  return true;
}

std::optional<float> RosCamera::get_distance(const cv::Point2f& pixel) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return get_distance_unlocked(pixel);
}

std::optional<float> RosCamera::get_distance_unlocked(
    const cv::Point2f& pixel) const {
  if (depth_.empty() || !std::isfinite(pixel.x) || !std::isfinite(pixel.y)) {
    return std::nullopt;
  }

  const std::int32_t center_x = cvRound(pixel.x);
  const std::int32_t center_y = cvRound(pixel.y);
  const cv::Rect region = cv::Rect(center_x - 2, center_y - 2, 5, 5) &
                          cv::Rect(0, 0, depth_.cols, depth_.rows);
  if (region.empty()) {
    return std::nullopt;
  }

  std::vector<float> depths;
  depths.reserve(static_cast<std::size_t>(region.area()));
  for (std::int32_t y = region.y; y < region.y + region.height; ++y) {
    for (std::int32_t x = region.x; x < region.x + region.width; ++x) {
      const float depth =
          depth_encoding_ == sensor_msgs::image_encodings::TYPE_16UC1
              ? static_cast<float>(depth_.at<std::uint16_t>(y, x)) * 0.001f
              : depth_.at<float>(y, x);
      if (depth >= 0.10f && depth <= 5.0f) {
        depths.push_back(depth);
      }
    }
  }
  if (depths.empty()) {
    return std::nullopt;
  }

  std::sort(depths.begin(), depths.end());
  return depths[depths.size() / 2];
}

std::optional<cv::Point3f> RosCamera::get_position(
    const cv::Point2f& pixel) const {
  std::lock_guard<std::mutex> lock(mutex_);
  const std::optional<float> distance = get_distance_unlocked(pixel);
  if (!distance || focal_x_ <= 0.0 || focal_y_ <= 0.0) {
    return std::nullopt;
  }

  const float x =
      static_cast<float>((pixel.x - center_x_) * *distance / focal_x_);
  const float y =
      static_cast<float>((pixel.y - center_y_) * *distance / focal_y_);
  return cv::Point3f(x, y, *distance);
}

std::uint64_t RosCamera::frame_sequence() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return frame_sequence_;
}
