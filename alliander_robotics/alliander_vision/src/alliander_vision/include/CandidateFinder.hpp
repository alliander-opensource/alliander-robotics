// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "Candidate.hpp"
#include "CandidateParams.hpp"

/**
 * @brief Finds separate foreground regions in a binary image.
 */
class CandidateFinder {
 public:
  /**
   * @brief Find every separate white region in a binary image. Nothing is
   * filtered on shape here, so all possible screwdrivers in the frame are
   * returned and judged later.
   * @param binary Binary image (CV_8U, white is foreground), for example
   * PreprocessResult::binary.
   * @param params Parameters that control noise filtering.
   * @return All candidates above the minimum area, largest first.
   */
  std::vector<Candidate> find(const cv::Mat& binary,
                              const CandidateParams& params) const;
};
