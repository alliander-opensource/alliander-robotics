// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "ProfileAnalyzer.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <opencv2/imgproc.hpp>

namespace {
/**
 * @brief Inclusive start and end indices of a contiguous profile segment.
 */
struct Run {
  /** @brief First index in the segment, or -1 when no segment exists. */
  std::int32_t begin = -1;
  /** @brief Last index in the segment, or -1 when no segment exists. */
  std::int32_t end = -1;

  std::int32_t size() const { return begin < 0 ? 0 : end - begin + 1; }
};

Run longest_run(const std::vector<bool>& mask) {
  Run best;
  std::int32_t start = -1;
  const std::int32_t n = static_cast<std::int32_t>(mask.size());
  for (std::int32_t i = 0; i <= n; ++i) {
    const bool on = i < n && mask[static_cast<std::size_t>(i)];
    if (on && start < 0) {
      start = i;
    } else if (!on && start >= 0) {
      if (best.size() < i - start) {
        best.begin = start;
        best.end = i - 1;
      }
      start = -1;
    }
  }
  return best;
}

double median(std::vector<double> values) {
  if (values.empty()) {
    return 0.0;
  }
  std::sort(values.begin(), values.end());
  return values[values.size() / 2];
}

std::vector<double> smooth(const std::vector<double>& values,
                           std::int32_t window) {
  const std::int32_t n = static_cast<std::int32_t>(values.size());
  const std::int32_t half = std::max(1, window) / 2;
  std::vector<double> result(values.size());
  for (std::int32_t i = 0; i < n; ++i) {
    double sum = 0.0;
    for (std::int32_t j = -half; j <= half; ++j) {
      const std::int32_t index = std::clamp(i + j, 0, n - 1);
      sum += values[static_cast<std::size_t>(index)];
    }
    result[static_cast<std::size_t>(i)] = sum / (2 * half + 1);
  }
  return result;
}

std::vector<double> measure_widths(const Candidate& candidate,
                                   std::int32_t bins) {
  const std::int32_t aligned_width =
      static_cast<std::int32_t>(std::ceil(candidate.length));
  const std::int32_t aligned_height =
      static_cast<std::int32_t>(std::ceil(candidate.width));
  if (aligned_width < 1 || aligned_height < 1) {
    return {};
  }

  const cv::Rect roi = cv::boundingRect(candidate.contour);
  cv::Mat mask = cv::Mat::zeros(roi.size(), CV_8U);
  cv::drawContours(mask, std::vector<std::vector<cv::Point>>{candidate.contour},
                   0, cv::Scalar(255), cv::FILLED, cv::LINE_8, cv::noArray(),
                   INT_MAX, -roi.tl());

  const cv::Point2f center = candidate.box.center - cv::Point2f(roi.tl());
  const double angle =
      std::atan2(candidate.axis.y, candidate.axis.x) * 180.0 / CV_PI;
  cv::Mat transform = cv::getRotationMatrix2D(center, angle, 1.0);
  transform.at<double>(0, 2) += candidate.length / 2.0 - center.x;
  transform.at<double>(1, 2) += candidate.width / 2.0 - center.y;

  cv::Mat aligned;
  cv::warpAffine(mask, aligned, transform,
                 cv::Size(aligned_width, aligned_height), cv::INTER_NEAREST);

  cv::Mat ones;
  aligned.convertTo(ones, CV_32F, 1.0 / 255.0);
  cv::Mat columns;
  cv::reduce(ones, columns, 0, cv::REDUCE_SUM);
  cv::Mat resized;
  cv::resize(columns, resized, cv::Size(std::max(1, bins), 1), 0, 0,
             cv::INTER_AREA);
  return std::vector<double>(resized.begin<float>(), resized.end<float>());
}
}  // namespace

ProfileResult ProfileAnalyzer::analyze(const Candidate& candidate,
                                       const ProfileParams& params) const {
  ProfileResult result;
  result.widths = measure_widths(candidate, params.bins);
  if (result.widths.empty()) {
    return result;
  }

  const std::vector<double> smoothed =
      smooth(result.widths, params.smoothing_window);
  const double max_width = *std::max_element(smoothed.begin(), smoothed.end());
  const double thick_limit = max_width * params.handle_min_percent / 100.0;
  const double thin_limit = max_width * params.shaft_max_percent / 100.0;

  std::vector<bool> thick(smoothed.size());
  std::vector<bool> thin(smoothed.size());
  for (size_t i = 0; i < smoothed.size(); ++i) {
    thick[i] = smoothed[i] >= thick_limit;
    thin[i] = smoothed[i] <= thin_limit;
  }

  const Run handle = longest_run(thick);
  const Run shaft = longest_run(thin);
  const double bin_length =
      candidate.length / static_cast<double>(result.widths.size());

  result.has_handle = handle.size() > 0;
  result.has_shaft = shaft.size() > 0;

  if (result.has_handle) {
    result.handle_begin = handle.begin;
    result.handle_end = handle.end;
    result.handle_length = handle.size() * bin_length;
    result.handle_width =
        median(std::vector<double>(result.widths.begin() + handle.begin,
                                   result.widths.begin() + handle.end + 1));
  }
  if (result.has_shaft) {
    result.shaft_begin = shaft.begin;
    result.shaft_end = shaft.end;
    result.shaft_length = shaft.size() * bin_length;
    result.shaft_width =
        median(std::vector<double>(result.widths.begin() + shaft.begin,
                                   result.widths.begin() + shaft.end + 1));
  }
  if (result.has_handle && result.has_shaft) {
    result.shaft_before_handle = shaft.begin < handle.begin;
    const std::int32_t gap_bins = result.shaft_before_handle
                                      ? handle.begin - shaft.end - 1
                                      : shaft.begin - handle.end - 1;
    result.gap_length = std::max(0, gap_bins) * bin_length;
    if (result.handle_width > 0.0) {
      result.shaft_width_ratio = result.shaft_width / result.handle_width;
    }
  }
  return result;
}
