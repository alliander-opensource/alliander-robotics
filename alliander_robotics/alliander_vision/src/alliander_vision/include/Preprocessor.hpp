// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>

#include "PreprocessParams.hpp"

/**
 * @brief Intermediate images produced while preprocessing one frame.
 */
struct PreprocessResult {
  /** @brief Grayscale version of the input frame. */
  cv::Mat gray;
  /** @brief Frame after bilateral smoothing. */
  cv::Mat smoothed;
  /** @brief Sobel edge response. */
  cv::Mat edges;
  /** @brief Edge image after erosion. */
  cv::Mat eroded;
  /** @brief Morphological gradient image. */
  cv::Mat gradient;
  /** @brief Binary foreground image used for candidate extraction. */
  cv::Mat binary;
};

/**
 * @brief Converts a camera frame into a binary image for candidate finding.
 */
class Preprocessor {
 public:
  /**
   * @brief Preprocess a frame to detect screwdrivers.
   * @param frame The input frame in BGR format.
   * @param params Preprocessing parameters to control the behavior of the
   * algorithm.
   * @return The preprocessed frame with the detected screwdrivers.
   */
  PreprocessResult process(const cv::Mat& frame,
                           const PreprocessParams& params) const;
};
