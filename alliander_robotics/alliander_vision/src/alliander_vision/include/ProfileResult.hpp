// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <vector>

/**
 * @brief Width profile of a candidate and the shaft and handle found in it.
 * All lengths are in pixels of the original frame.
 */
struct ProfileResult {
  /**
   * @brief Width at each sampled position along the candidate's long axis.
   * Bin 0 is at the start of the candidate's axis vector.
   */
  std::vector<double> widths;

  /** @brief True if a thick handle region was found. */
  bool has_handle = false;

  /** @brief True if a thin shaft region was found. */
  bool has_shaft = false;

  /** @brief First handle bin, inclusive; -1 if no handle was found. */
  std::int32_t handle_begin = -1;
  /** @brief Last handle bin, inclusive; -1 if no handle was found. */
  std::int32_t handle_end = -1;

  /** @brief First shaft bin, inclusive; -1 if no shaft was found. */
  std::int32_t shaft_begin = -1;
  /** @brief Last shaft bin, inclusive; -1 if no shaft was found. */
  std::int32_t shaft_end = -1;

  /** @brief Median width of the handle in pixels. */
  double handle_width = 0.0;
  /** @brief Median width of the shaft in pixels. */
  double shaft_width = 0.0;

  /** @brief Length of the handle along the candidate axis in pixels. */
  double handle_length = 0.0;
  /** @brief Length of the shaft along the candidate axis in pixels. */
  double shaft_length = 0.0;

  /**
   * @brief Length in pixels of transition bins between shaft and handle.
   * Zero when the regions touch.
   */
  double gap_length = 0.0;

  /** @brief Shaft-width-to-handle-width ratio. */
  double shaft_width_ratio = 0.0;

  /** @brief True if the shaft precedes the handle along the candidate axis. */
  bool shaft_before_handle = false;
};
