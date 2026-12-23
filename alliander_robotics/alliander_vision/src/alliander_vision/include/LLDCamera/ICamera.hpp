// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <optional>

/**
 * @brief Interface for camera drivers.
 *
 * Pixel coordinates refer to the latest color frame; distances and positions
 * are measured in metres in camera coordinates.
 */
class ICamera {
 public:
  virtual ~ICamera() = default;

  /**
   * @brief Get the next frame from the camera.
   * @param frame Will be filled with the frame.
   * @return false if no frame was available. A camera can fail on the first
   * few reads while it starts up, so the caller should not give up at the
   * first failure.
   */
  virtual bool get_frame(cv::Mat& frame) = 0;

  /**
   * @brief Get the distance to the object at the given pixel.
   * @param pixel The pixel to get the distance for.
   * @return The distance to the object at the given pixel, or std::nullopt
   * if the distance could not be determined.
   */
  virtual std::optional<float> get_distance(const cv::Point2f& pixel) const = 0;

  /**
   * @brief Get the 3D position of the object at the given pixel.
   * @param pixel The pixel to get the position for.
   * @return The 3D position of the object at the given pixel, or std::nullopt
   * if the position could not be determined.
   */
  virtual std::optional<cv::Point3f> get_position(
      const cv::Point2f& pixel) const = 0;
};
