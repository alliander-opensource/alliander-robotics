// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <vector>

/**
 * @brief One contour found in the binary image, with measurements used to
 * decide whether it is a screwdriver.
 */
struct Candidate {
  /** @brief The outer contour of the white region. */
  std::vector<cv::Point> contour;

  /** @brief The smallest rotated rectangle around the contour. */
  cv::RotatedRect box;

  /** @brief The contour area in square pixels. */
  double area = 0.0;

  /** @brief Length of the box's long side in pixels. */
  double length = 0.0;

  /** @brief Length of the box's short side in pixels. */
  double width = 0.0;

  /**
   * @brief Unit vector along the box's long side in image coordinates (y down).
   * Its sign is arbitrary and may point to either end of the object.
   */
  cv::Point2f axis = cv::Point2f(1.0f, 0.0f);

  /** @brief The length-to-width ratio of the bounding box. */
  double aspect_ratio = 0.0;

  /**
   * @brief Contour area divided by box area, from 0 to 1.
   * Solid bars approach 1; screwdrivers with thin shafts are lower.
   */
  double fill_ratio = 0.0;
};
