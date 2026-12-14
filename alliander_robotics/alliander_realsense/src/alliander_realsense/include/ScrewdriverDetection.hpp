// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include "DetectorParams.hpp"
#include "IObjectDetection.hpp"
#include "ScrewdriverDetector.hpp"

/**
 * @brief Finds screwdrivers and returns their position in camera coordinates.
 */
class ScrewdriverDetection final : public IObjectDetection {
 public:
  /**
   * @brief Create a screwdriver detector with the supplied configuration.
   *
   * @param params Parameters for the screwdriver image-processing pipeline.
   */
  explicit ScrewdriverDetection(DetectorParams params);

  /**
   * @brief Detect the first supported object in a frame acquired from the
   * camera.
   *
   * @param camera to use for object detection.
   * @return point in camera coordinates of the detected object, or std::nullopt
   * if no object was detected.
   */
  std::optional<ObjectDetectionResult> find_object(ICamera& camera) override;

 protected:
  /**
   * @brief Convert a detected color-frame pixel to its camera-coordinate
   * position.
   *
   * @param camera to use for distance detection.
   * @param pixel to get distance of
   * @return xyz position of the detected object at the given pixel in camera
   * coordinates, or std::nullopt if no object was detected at that pixel.
   */
  std::optional<cv::Point3f> get_distance(
      const ICamera& camera, const cv::Point2f& pixel) const override;

 private:
  /** @brief Image-processing pipeline used to find screwdriver candidates. */
  ScrewdriverDetector detector_;
  /** @brief Configuration passed to the image-processing pipeline. */
  DetectorParams params_;
};
