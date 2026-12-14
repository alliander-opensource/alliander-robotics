// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <librealsense2/hpp/rs_pipeline.hpp>
#include <optional>

#include "ICamera.hpp"

/**
 * @brief Camera driver that provides aligned RealSense color and depth frames.
 */
class RealSenseCamera : public ICamera {
 public:
  /** @brief Open the RealSense camera and start the color and depth streams.
   * @throw rs2::error if the camera could not be opened.
   */
  void open();

  /** @brief Get the next color frame from the camera.
   * @param frame Will be filled with the BGR color frame.
   * @return false if no frame was available (camera not started or failed).
   */
  bool get_frame(cv::Mat& frame) override;

  /** @brief Get the distance at a color-frame pixel.
   * @param pixel Pixel coordinates in the color frame.
   * @return The distance in metres, or no value if depth is unavailable or
   * invalid there.
   */
  std::optional<float> get_distance(const cv::Point2f& pixel) const override;

  /** @brief Get the 3D camera-coordinate position at a color-frame pixel.
   * @param pixel Pixel coordinates in the color frame.
   * @return The position in metres, or no value if depth is unavailable or
   * invalid there.
   */
  std::optional<cv::Point3f> get_position(
      const cv::Point2f& pixel) const override;

 private:
  /** @brief RealSense pipeline used to acquire camera frames. */
  rs2::pipeline pipeline_;
  /** @brief Alignment operation that maps depth pixels to the color stream. */
  rs2::align depth_align_{RS2_STREAM_COLOR};
  /** @brief Active profile describing the configured RealSense streams. */
  rs2::pipeline_profile profile_;
  /** @brief Intrinsic calibration of the color stream. */
  rs2_intrinsics color_intrinsics_{};
  /** @brief Latest depth frame aligned to the color image. */
  cv::Mat depth_;
  /** @brief Conversion factor from raw depth units to metres. */
  float depth_scale_ = 0.001f;
  /** @brief Whether the RealSense pipeline has been started. */
  bool started_ = false;
};
