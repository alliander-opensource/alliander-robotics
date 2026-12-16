// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>

/**
 * @brief Common interface for algorithms that find objects in an image.
 */
template <typename Result, typename Params>
class ObjectFinder {
 public:
  virtual ~ObjectFinder() = default;

  /** @brief Find objects in a frame.
   * @param frame BGR frame from a FrameSource.
   * @param params All settings of the algorithm.
   * @return The result of the algorithm, including intermediate results if
   * applicable.
   */
  virtual Result find(const cv::Mat& frame, const Params& params) const = 0;
};
