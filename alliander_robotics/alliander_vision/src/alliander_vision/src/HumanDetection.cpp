// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "HumanDetection.hpp"

#include <algorithm>
#include <cmath>
#include <opencv2/imgproc.hpp>
#include <optional>
#include <vector>

HumanDetection::HumanDetection() = default;

std::optional<ObjectDetectionResult> HumanDetection::find_object(
    ICamera& camera) {
  cv::Mat frame;
  if (!camera.get_frame(frame) || frame.empty()) {
    return std::nullopt;
  }

  const std::vector<cv::Rect> people = detect(frame);
  if (people.empty()) {
    return std::nullopt;
  }

  std::pair<float, cv::Point3f> min_dis = {std::numeric_limits<float>::max(),
                                           cv::Point3f(0.0f, 0.0f, 0.0f)};

  for (const cv::Rect& motion : people) {
    const cv::Point2f samples[] = {
        cv::Point2f(static_cast<float>(motion.x) +
                        static_cast<float>(motion.width) / 2.0f,
                    static_cast<float>(motion.y) +
                        static_cast<float>(motion.height) / 2.0f),
        cv::Point2f(static_cast<float>(motion.x), static_cast<float>(motion.y)),
        cv::Point2f(static_cast<float>(motion.x + motion.width - 1),
                    static_cast<float>(motion.y)),
        cv::Point2f(static_cast<float>(motion.x),
                    static_cast<float>(motion.y + motion.height - 1)),
        cv::Point2f(static_cast<float>(motion.x + motion.width - 1),
                    static_cast<float>(motion.y + motion.height - 1))};

    for (const cv::Point2f& pixel : samples) {
      const std::optional<cv::Point3f> point = get_distance(camera, pixel);
      if (point) {
        const float distance =
            squared_distance(*point, cv::Point3f(0.0f, 0.0f, 0.0f));
        if (distance < min_dis.first) {
          min_dis = {distance, *point};
        }
      }
    }
  }

  if (min_dis.first == std::numeric_limits<float>::max()) {
    return std::nullopt;
  }

  return ObjectDetectionResult{min_dis.second, std::nullopt};
}

float HumanDetection::squared_distance(const cv::Point3f& lhs,
                                       const cv::Point3f& rhs) {
  const float dx = lhs.x - rhs.x;
  const float dy = lhs.y - rhs.y;
  const float dz = lhs.z - rhs.z;
  return dx * dx + dy * dy + dz * dz;
}

std::vector<cv::Rect> HumanDetection::detect(const cv::Mat& frame) const {
  if (frame.empty() || (frame.channels() != 1 && frame.channels() != 3 &&
                        frame.channels() != 4)) {
    return {};
  }

  cv::Mat gray;
  if (frame.channels() == 1) {
    gray = frame.clone();
  } else {
    cv::cvtColor(
        frame, gray,
        frame.channels() == 3 ? cv::COLOR_BGR2GRAY : cv::COLOR_BGRA2GRAY);
  }
  cv::GaussianBlur(gray, gray, cv::Size(5, 5), 0);

  if (previous_.empty() || previous_.size() != gray.size() ||
      previous_.type() != gray.type()) {
    older_.release();
    previous_ = gray;
    return {};
  }
  if (older_.empty()) {
    older_ = previous_;
    previous_ = gray;
    return {};
  }

  cv::Mat diff1;
  cv::Mat diff2;
  cv::Mat mask;
  cv::absdiff(older_, previous_, diff1);
  cv::absdiff(previous_, gray, diff2);
  cv::threshold(diff1, diff1, 25, 255, cv::THRESH_BINARY);
  cv::threshold(diff2, diff2, 25, 255, cv::THRESH_BINARY);
  cv::bitwise_and(diff1, diff2, mask);

  older_ = previous_;
  previous_ = gray;

  cv::dilate(mask, mask,
             cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(15, 15)));

  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

  constexpr double MINIMUM_AREA = 500.0;
  std::vector<cv::Rect> regions;
  for (const std::vector<cv::Point>& contour : contours) {
    const cv::Rect bounds = cv::boundingRect(contour);
    if (static_cast<double>(bounds.area()) >= MINIMUM_AREA) {
      regions.push_back(bounds);
    }
  }
  return regions;
}

std::optional<cv::Point3f> HumanDetection::get_distance(
    const ICamera& camera, const cv::Point2f& pixel) const {
  return camera.get_position(pixel);
}
