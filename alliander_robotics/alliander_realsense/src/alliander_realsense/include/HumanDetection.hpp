// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "IObjectDetection.hpp"

/**
 * @brief Detects moving image regions and reports them as human candidates.
 */
class HumanDetection : public IObjectDetection {
 public:
  /** @brief Initialize the frame history used to detect motion. */
  HumanDetection();

  /**
   * @brief Return the most representative 3D position of detected motion.
   *
   * @param camera to use for object detection.
   * @return an observed point in camera coordinates near the median of the
   * detected motion positions, or std::nullopt if no valid position was found.
   */
  std::optional<ObjectDetectionResult> find_object(ICamera& camera) override;

  /**
   * @brief Calculate the squared Euclidean distance between two 3D points.
   * @param lhs First point.
   * @param rhs Second point.
   * @return Squared distance between the points.
   */
  float squared_distance(const cv::Point3f& lhs, const cv::Point3f& rhs);

  /**
   * @brief Detect moving regions in the given frame.
   *
   * @param frame to detect people in.
   * @return bounding boxes of moving regions, displayed as human candidates.
   */
  std::vector<cv::Rect> detect(const cv::Mat& frame) const;

 protected:
  /**
   * @brief get the xyz position of a detected person at the given pixel in
   * camera coordinates.
   *
   * @param camera to use for distance detection.
   * @param pixel to get distance of
   * @return xyz position of the detected person at the given pixel in camera
   * coordinates, or std::nullopt if no person was detected at that pixel.
   */
  std::optional<cv::Point3f> get_distance(
      const ICamera& camera, const cv::Point2f& pixel) const override;

 private:
  /** @brief Grayscale frame from two capture steps ago. */
  mutable cv::Mat older_;
  /** @brief Most recently captured grayscale frame. */
  mutable cv::Mat previous_;
};
