// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include "CandidateParams.hpp"
#include "PofileParams.hpp"
#include "PreprocessParams.hpp"
#include "ScrewdriverParams.hpp"

/**
 * @brief Groups all preprocessing, candidate, profile, and classifier
 * settings for a detection run.
 */
struct DetectorParams {
  /** @brief Settings for preparing the input frame. */
  PreprocessParams preprocess;
  /** @brief Settings for extracting candidate regions. */
  CandidateParams candidate;
  /** @brief Settings for measuring candidate width profiles. */
  ProfileParams profile;
  /** @brief Thresholds for classifying screwdriver candidates. */
  ScrewdriverParams screwdriver;
};
