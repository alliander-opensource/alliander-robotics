// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include "Candidate.hpp"
#include "PofileParams.hpp"
#include "ProfileResult.hpp"

/**
 * @brief Measures a candidate's width profile and locates shaft and handle
 * regions.
 */
class ProfileAnalyzer {
 public:
  /**
   * @brief Measure the width of a candidate along its long axis and look for
   * a thin part (shaft) and a thick part (handle).
   * @param candidate The candidate to analyse.
   * @param params Parameters of the measurement.
   * @return The profile and the parts found. has_shaft and has_handle tell
   * whether the parts were found; deciding what that means is left to the
   * classifier.
   */
  ProfileResult analyze(const Candidate& candidate,
                        const ProfileParams& params) const;
};
