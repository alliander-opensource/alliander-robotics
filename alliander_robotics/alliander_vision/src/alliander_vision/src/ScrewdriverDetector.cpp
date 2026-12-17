// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "ScrewdriverDetector.hpp"

std::vector<Detection> DetectorOutput::screwdrivers() const {
  std::vector<Detection> result;
  std::copy_if(
      detections.begin(), detections.end(), std::back_inserter(result),
      [](const Detection& detection) { return detection.is_screwdriver; });
  return result;
}

std::vector<cv::Point2f> DetectorOutput::handle_centers() const {
  std::vector<cv::Point2f> result;
  for (const Detection& detection : detections) {
    if (detection.is_screwdriver) {
      result.push_back(detection.handle_center);
    }
  }
  return result;
}

DetectorOutput ScrewdriverDetector::detect(const cv::Mat& frame,
                                           const DetectorParams& params) const {
  DetectorOutput output;
  output.stages = preprocessor_.process(frame, params.preprocess);
  const std::vector<Candidate> candidates =
      candidate_finder_.find(output.stages.binary, params.candidate);
  for (const Candidate& candidate : candidates) {
    output.candidates.push_back(candidate);
    output.profiles.push_back(
        profile_analyzer_.analyze(candidate, params.profile));
    output.detections.push_back(classifier_.classify(
        candidate, output.profiles.back(), params.screwdriver));
    if (output.detections.back().is_screwdriver) {
      break;
    }
  }
  return output;
}
