// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>

/**
 * @brief Settings for sampling and segmenting a candidate's width profile.
 */
struct ProfileParams {
  /**
   * @brief Number of positions along the long axis where width is measured.
   */
  std::uint16_t bins = 100;

  /**
   * @brief Moving-average window size in bins; 1 disables smoothing.
   */
  std::uint8_t smoothing_window = 5;

  /** @brief Minimum percentage of maximum width for a bin to count as handle.
   */
  std::uint8_t handle_min_percent = 60;

  /**
   * @brief Maximum percentage of maximum width for a bin to count as shaft.
   * Values between this threshold and handle_min_percent are transition bins.
   */
  std::uint8_t shaft_max_percent = 50;
};
