// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <string>

#include "Candidate.hpp"
#include "ProfileResult.hpp"

/**
 * @brief The verdict and output measurements for one candidate.
 */
struct Detection {
  /** @brief Candidate that was judged, with its measurements. */
  Candidate candidate;

  /** @brief Width profile measured for the candidate. */
  ProfileResult profile;

  /** @brief True if the candidate passed every screwdriver criterion. */
  bool is_screwdriver = false;

  /**
   * @brief Empty for a screwdriver; otherwise describes the first failed
   * criterion.
   */
  std::string reject_reason;

  /** @brief Shaft-tip position in the frame; set only for a screwdriver. */
  cv::Point2f tip;

  /**
   * @brief Handle centre in frame pixels (origin top-left, x right, y down).
   * Set only for a screwdriver.
   */
  cv::Point2f handle_center;

  /** @brief Unit vector from the handle toward the tip; set only for a
   * screwdriver. */
  cv::Point2f direction;
};
