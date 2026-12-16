// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "Candidate.hpp"
#include "CandidateFinder.hpp"
#include "Detection.hpp"
#include "DetectorParams.hpp"
#include "ObjectFinder.hpp"
#include "Preprocessor.hpp"
#include "ProfileAnalyzer.hpp"
#include "ProfileResult.hpp"
#include "ScrewdriverClassifier.hpp"

/**
 * @brief All results for one frame, including intermediate images for tuning.
 */
struct DetectorOutput {
  /** @brief Intermediate images produced by preprocessing. */
  PreprocessResult stages;

  /** @brief Candidate contours found in the frame. */
  std::vector<Candidate> candidates;
  /** @brief Width profiles corresponding to candidates by index. */
  std::vector<ProfileResult> profiles;
  /** @brief Classification results corresponding to candidates by index. */
  std::vector<Detection> detections;

  /**
   * @brief Return only detections classified as screwdrivers.
   * @return Detections classified as screwdrivers, in candidate order.
   */
  std::vector<Detection> screwdrivers() const;

  /**
   * @brief Get the handle centre of every screwdriver that was found.
   * @return One point per screwdriver in frame pixels (origin top-left,
   * x right, y down), in the same order as screwdrivers(). Empty if none.
   */
  std::vector<cv::Point2f> handle_centers() const;
};

/**
 * @brief Runs the complete screwdriver-detection pipeline on a frame.
 */
class ScrewdriverDetector
    : public ObjectFinder<DetectorOutput, DetectorParams> {
 public:
  /**
   * @brief Find all screwdrivers in a frame.
   * @param frame BGR frame from a FrameSource.
   * @param params All settings of the detector.
   * @return The result of every step; use screwdrivers() for the final list.
   */
  DetectorOutput detect(const cv::Mat& frame,
                        const DetectorParams& params) const;

  DetectorOutput find(const cv::Mat& frame,
                      const DetectorParams& params) const override {
    return detect(frame, params);
  }

 private:
  /** @brief Prepares the input frame for contour extraction. */
  Preprocessor preprocessor_;
  /** @brief Extracts candidate regions from the binary image. */
  CandidateFinder candidate_finder_;
  /** @brief Measures the shaft and handle profile of each candidate. */
  ProfileAnalyzer profile_analyzer_;
  /** @brief Applies thresholds to produce screwdriver verdicts. */
  ScrewdriverClassifier classifier_;
};
