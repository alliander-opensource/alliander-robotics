// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "CandidateFinder.hpp"

#include <algorithm>
#include <cstdint>
#include <opencv2/imgproc.hpp>

std::vector<Candidate> CandidateFinder::find(
    const cv::Mat& binary, const CandidateParams& params) const {
  cv::Mat closed;
  const std::uint8_t k =
      std::max(static_cast<uint8_t>(1), params.close_kernel_size);
  cv::morphologyEx(binary, closed, cv::MORPH_CLOSE,
                   cv::getStructuringElement(cv::MORPH_RECT, cv::Size(k, k)));

  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(closed, contours, cv::RETR_EXTERNAL,
                   cv::CHAIN_APPROX_SIMPLE);

  const double min_area =
      static_cast<double>(binary.total()) * params.min_area_permille / 1000.0;

  std::vector<Candidate> candidates;
  for (const auto& contour : contours) {
    const double area = cv::contourArea(contour);
    if (area < min_area) {
      continue;
    }

    Candidate candidate;
    candidate.contour = contour;
    candidate.box = cv::minAreaRect(contour);
    candidate.area = area;
    candidate.length =
        std::max(candidate.box.size.width, candidate.box.size.height);
    candidate.width =
        std::min(candidate.box.size.width, candidate.box.size.height);
    cv::Point2f corners[4];
    candidate.box.points(corners);
    const cv::Point2f edge1 = corners[1] - corners[0];
    const cv::Point2f edge2 = corners[2] - corners[1];
    const cv::Point2f long_edge =
        cv::norm(edge1) >= cv::norm(edge2) ? edge1 : edge2;
    const double long_edge_length = cv::norm(long_edge);
    if (long_edge_length > 0.0) {
      candidate.axis = long_edge * static_cast<float>(1.0 / long_edge_length);
    }
    if (candidate.width > 0.0) {
      candidate.aspect_ratio = candidate.length / candidate.width;
      candidate.fill_ratio = area / (candidate.length * candidate.width);
    }
    candidates.push_back(candidate);
  }

  std::sort(
      candidates.begin(), candidates.end(),
      [](const Candidate& a, const Candidate& b) { return a.area > b.area; });
  return candidates;
}
