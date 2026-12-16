// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

/**
 * @brief Settings for filtering and joining candidate contours.
 */
struct CandidateParams {
  /**
   * @brief Minimum contour area as per mille of the frame area.
   * Smaller contours are ignored as noise.
   */
  std::uint8_t min_area_permille = 2;

  /**
   * @brief Closing-kernel size used to bridge small gaps in the binary image.
   * A value of 1 disables closing.
   */
  std::uint8_t close_kernel_size = 3;
};
