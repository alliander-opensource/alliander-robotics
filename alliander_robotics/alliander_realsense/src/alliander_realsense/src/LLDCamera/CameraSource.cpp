// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "../../include/LLDCamera/CameraSource.hpp"

#include <cstdint>
#include <sstream>

CameraSource::CameraSource(std::uint8_t device_index) {
  capture_.open(device_index, cv::CAP_V4L2);
  if (!capture_.isOpened()) {
    std::ostringstream device_path;
    device_path << "/dev/video" << device_index;
    capture_.open(device_path.str(), cv::CAP_V4L2);
  }
}

bool CameraSource::is_opened() const { return capture_.isOpened(); }

bool CameraSource::get_frame(cv::Mat& frame) {
  capture_.read(frame);
  return !frame.empty();
}

std::optional<float> CameraSource::get_distance(
    const cv::Point2f& /*pixel*/) const {
  return std::nullopt;
}

std::optional<cv::Point3f> CameraSource::get_position(
    const cv::Point2f& /*pixel*/) const {
  return std::nullopt;
}
