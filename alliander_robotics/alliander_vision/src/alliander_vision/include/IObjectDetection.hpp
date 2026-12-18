// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <optional>

#include "LLDCamera/ICamera.hpp"

/**
 * @brief A detected point and an optional second point defining its axis.
 */
struct ObjectDetectionResult {
  /** @brief Position of the detected object in camera coordinates. */
  cv::Point3f position;
  /** @brief Optional second point defining the orientation of the detected
   * object. */
  std::optional<cv::Point3f> orientation_reference;
};

/**
 * @brief Interface for object detectors that return a point in camera
 * coordinates.
 */
class IObjectDetection {
 public:
  virtual ~IObjectDetection() = default;

  /**
   * @brief finds a object using the given camera
   *
   * @param camera to detect object with
   * @return xyz-position of the object relative to the base, std::nullopt if no
   * distance camera is found
   */
  virtual std::optional<ObjectDetectionResult> find_object(ICamera& camera) = 0;

 protected:
  /**
   * @brief get the distance of a pixel point.
   *
   * @param camera to detect distance
   * @param pixel to detect distance of
   * @return xyz-position of the object relative to the base, std::nullopt if no
   * distance camera is found
   */
  virtual std::optional<cv::Point3f> get_distance(
      const ICamera& camera, const cv::Point2f& pixel) const = 0;
};
