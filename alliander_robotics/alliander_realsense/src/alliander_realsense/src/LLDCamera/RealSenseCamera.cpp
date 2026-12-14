// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "../../include/LLDCamera/RealSenseCamera.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

void RealSenseCamera::open() {
  rs2::config config;
  config.enable_stream(RS2_STREAM_COLOR, 1280, 720, RS2_FORMAT_BGR8, 30);
  config.enable_stream(RS2_STREAM_DEPTH, 1280, 720, RS2_FORMAT_Z16, 30);
  profile_ = pipeline_.start(config);
  started_ = true;
  depth_scale_ =
      profile_.get_device().first<rs2::depth_sensor>().get_depth_scale();
  color_intrinsics_ = profile_.get_stream(RS2_STREAM_COLOR)
                          .as<rs2::video_stream_profile>()
                          .get_intrinsics();
}

bool RealSenseCamera::get_frame(cv::Mat& frame) {
  if (!started_) {
    return false;
  }

  const rs2::frameset frames =
      depth_align_.process(pipeline_.wait_for_frames());
  const rs2::video_frame color = frames.get_color_frame();
  const rs2::depth_frame depth = frames.get_depth_frame();
  if (!color || !depth) {
    depth_.release();
    return false;
  }

  frame = cv::Mat(color.get_height(), color.get_width(), CV_8UC3,
                  const_cast<void*>(color.get_data()))
              .clone();
  depth_ = cv::Mat(depth.get_height(), depth.get_width(), CV_16UC1,
                   const_cast<void*>(depth.get_data()))
               .clone();
  return !frame.empty() && !depth_.empty();
}

std::optional<float> RealSenseCamera::get_distance(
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
  depths.reserve(static_cast<size_t>(region.area()));
  for (std::int32_t y = region.y; y < region.y + region.height; ++y) {
    for (std::int32_t x = region.x; x < region.x + region.width; ++x) {
      const float distance =
          static_cast<float>(depth_.at<uint16_t>(y, x)) * depth_scale_;
      if (distance >= 0.10f && distance <= 5.0f) {
        depths.push_back(distance);
      }
    }
  }
  if (depths.empty()) {
    return std::nullopt;
  }

  std::sort(depths.begin(), depths.end());
  return depths[depths.size() / 2];
}

std::optional<cv::Point3f> RealSenseCamera::get_position(
    const cv::Point2f& pixel) const {
  const std::optional<float> distance = get_distance(pixel);
  if (!distance) {
    return std::nullopt;
  }

  const float image_pixel[2] = {pixel.x, pixel.y};
  float position[3] = {};
  rs2_deproject_pixel_to_point(position, &color_intrinsics_, image_pixel,
                               *distance);
  return cv::Point3f(position[0], position[1], position[2]);
}
