// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include "Candidate.hpp"
#include "Detection.hpp"
#include "ProfileResult.hpp"
#include "ScrewdriverParams.hpp"

/**
 * @brief Classifies measured candidate geometry against screwdriver
 * thresholds.
 */
class ScrewdriverClassifier {
 public:
  /**
   * @brief Decide whether a candidate is a screwdriver by checking its
   * measurements and its width profile against the thresholds.
   * @param candidate The candidate with its measurements.
   * @param profile The width profile of that candidate.
   * @param params The thresholds.
   * @return The verdict. For a screwdriver it also holds the tip and the
   * pointing direction, otherwise the reason for rejection.
   */
  Detection classify(const Candidate& candidate, const ProfileResult& profile,
                     const ScrewdriverParams& params) const;
};
