// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "ICamera.hpp"

/**
 * @brief OpenCV camera driver for a video-capture device.
 */
class CameraSource : public ICamera {
 public:
  /**
   * @brief Open the camera.
   * @param device_index Index of the camera: 0 for the built-in webcam, 6 for
   * the external camera.
   */
  explicit CameraSource(std::uint8_t device_index = 6);

  /**
   * @brief Check if the camera was opened successfully.
   * @return true if the camera was opened successfully.
   */
  bool is_opened() const;

  /**
   * @brief Get the next frame from the camera.
   * @param frame Will be filled with the frame.
   * @return false if no frame was available. A camera can fail on the first
   * few reads while it starts up, so the caller should not give up at the
   * first failure.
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

 private:
  /** @brief OpenCV capture handle for the configured device. */
  cv::VideoCapture capture_;
};
