// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "ScrewdriverDetection.hpp"

#include <utility>
#include <vector>

ScrewdriverDetection::ScrewdriverDetection(DetectorParams params)
    : params_(std::move(params)) {}

std::optional<ObjectDetectionResult> ScrewdriverDetection::find_object(
    ICamera& camera) {
  cv::Mat frame;
  if (!camera.get_frame(frame)) {
    return std::nullopt;
  }

  const DetectorOutput output = detector_.find(frame, params_);
  const std::vector<Detection> screwdrivers = output.screwdrivers();
  if (screwdrivers.empty()) {
    return std::nullopt;
  }
  const Detection& screwdriver = screwdrivers.front();
  const std::optional<cv::Point3f> handle =
      get_distance(camera, screwdriver.handle_center);
  const std::optional<cv::Point3f> tip = get_distance(camera, screwdriver.tip);
  if (!handle || !tip) {
    return std::nullopt;
  }
  return ObjectDetectionResult{*handle, *tip};
}

std::optional<cv::Point3f> ScrewdriverDetection::get_distance(
    const ICamera& camera, const cv::Point2f& pixel) const {
  return camera.get_position(pixel);
}
