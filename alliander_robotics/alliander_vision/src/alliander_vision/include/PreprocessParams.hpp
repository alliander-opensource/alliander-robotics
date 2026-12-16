// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

/**
 * @brief Kernel sizes and strengths used to preprocess camera frames.
 */
struct PreprocessParams {
  /** @brief Diameter of the bilateral smoothing filter. */
  std::int32_t bilateral_diameter = 9;
  /** @brief Color-space sigma for the bilateral filter. */
  std::int32_t bilateral_sigma_color = 250;
  /** @brief Coordinate-space sigma for the bilateral filter. */
  std::int32_t bilateral_sigma_space = 136;

  /** @brief Kernel size used by the Sobel edge operator. */
  std::int32_t sobel_kernel_size = 3;
  /** @brief Percentage gain applied to the Sobel response. */
  std::int32_t sobel_gain_percent = 361;

  /** @brief Kernel size used for image erosion. */
  std::int32_t erode_kernel_size = 1;
  /** @brief OpenCV structuring-element shape used for erosion. */
  std::int32_t erode_kernel_shape = 0;
  /** @brief Number of erosion iterations. */
  std::int32_t erode_iterations = 1;

  /** @brief Kernel size used to calculate the morphological gradient. */
  std::int32_t gradient_kernel_size = 5;
  /** @brief OpenCV structuring-element shape used for the gradient. */
  std::int32_t gradient_kernel_shape = 0;
  /** @brief Number of morphological-gradient iterations. */
  std::int32_t gradient_iterations = 2;
};
