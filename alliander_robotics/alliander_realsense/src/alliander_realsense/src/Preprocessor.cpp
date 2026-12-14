// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "Preprocessor.hpp"

#include <algorithm>
#include <cstdint>
#include <opencv2/imgproc.hpp>

namespace {
std::int32_t at_least_one(std::int32_t value) { return std::max(1, value); }

std::int32_t valid_sobel_kernel(std::int32_t value) {
  if (value <= 1) return 1;
  if (value <= 3) return 3;
  if (value <= 5) return 5;
  return 7;
}

cv::Mat make_kernel(std::int32_t shape, std::int32_t size) {
  const std::int32_t clamped_shape = std::clamp(shape, 0, 2);
  const std::int32_t s = at_least_one(size);
  return cv::getStructuringElement(clamped_shape, cv::Size(s, s));
}
}  // namespace

PreprocessResult Preprocessor::process(const cv::Mat& frame,
                                       const PreprocessParams& params) const {
  PreprocessResult result;

  cv::cvtColor(frame, result.gray, cv::COLOR_BGR2GRAY);

  cv::bilateralFilter(
      result.gray, result.smoothed, at_least_one(params.bilateral_diameter),
      params.bilateral_sigma_color, params.bilateral_sigma_space);

  cv::Mat grad_x;
  cv::Mat grad_y;
  const std::int32_t sobel_kernel =
      valid_sobel_kernel(params.sobel_kernel_size);
  cv::Sobel(result.smoothed, grad_x, CV_32F, 1, 0, sobel_kernel);
  cv::Sobel(result.smoothed, grad_y, CV_32F, 0, 1, sobel_kernel);
  cv::Mat magnitude;
  cv::magnitude(grad_x, grad_y, magnitude);
  magnitude.convertTo(result.edges, CV_8U, params.sobel_gain_percent / 100.0);

  cv::erode(result.edges, result.eroded,
            make_kernel(params.erode_kernel_shape, params.erode_kernel_size),
            cv::Point(-1, -1), at_least_one(params.erode_iterations));

  cv::morphologyEx(
      result.eroded, result.gradient, cv::MORPH_GRADIENT,
      make_kernel(params.gradient_kernel_shape, params.gradient_kernel_size),
      cv::Point(-1, -1), at_least_one(params.gradient_iterations));

  cv::threshold(result.gradient, result.binary, 0, 255,
                cv::THRESH_BINARY | cv::THRESH_OTSU);

  return result;
}
