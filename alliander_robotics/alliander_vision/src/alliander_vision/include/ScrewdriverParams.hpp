// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

/**
 * @brief Thresholds used to decide whether a candidate is a screwdriver.
 * Integer values are suitable for GUI slider controls.
 */
struct ScrewdriverParams {
  /** @brief Minimum bounding-box length-to-width ratio in tenths. */
  std::int32_t min_aspect_ratio_tenths = 40;
  /** @brief Maximum bounding-box length-to-width ratio in tenths. */
  std::int32_t max_aspect_ratio_tenths = 200;

  /** @brief Maximum contour-to-box area ratio, expressed as a percentage. */
  std::int32_t max_fill_percent = 80;

  /** @brief Minimum shaft-to-handle width ratio, expressed as a percentage. */
  std::int32_t min_shaft_width_percent = 5;
  /** @brief Maximum shaft-to-handle width ratio, expressed as a percentage. */
  std::int32_t max_shaft_width_percent = 60;

  /** @brief Minimum shaft length as a percentage of the candidate length. */
  std::int32_t min_shaft_length_percent = 25;
  /** @brief Maximum shaft length as a percentage of the candidate length. */
  std::int32_t max_shaft_length_percent = 80;

  /** @brief Minimum handle length as a percentage of the candidate length. */
  std::int32_t min_handle_length_percent = 15;
  /** @brief Maximum handle length as a percentage of the candidate length. */
  std::int32_t max_handle_length_percent = 60;

  /** @brief Maximum shaft-to-handle transition length as a percentage. */
  std::int32_t max_gap_percent = 15;
};
