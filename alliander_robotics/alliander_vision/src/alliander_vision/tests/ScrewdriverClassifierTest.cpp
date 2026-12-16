// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include "ScrewdriverClassifier.hpp"

namespace {
Candidate valid_candidate() {
  Candidate candidate;
  candidate.box.center = cv::Point2f(50.0f, 60.0f);
  candidate.length = 100.0;
  candidate.width = 12.5;
  candidate.axis = cv::Point2f(0.0f, 1.0f);
  candidate.aspect_ratio = 8.0;
  candidate.fill_ratio = 0.5;
  return candidate;
}

ProfileResult valid_profile() {
  ProfileResult profile;
  profile.widths.resize(100, 1.0);
  profile.has_shaft = true;
  profile.has_handle = true;
  profile.shaft_begin = 0;
  profile.shaft_end = 59;
  profile.handle_begin = 70;
  profile.handle_end = 99;
  profile.shaft_length = 60.0;
  profile.handle_length = 30.0;
  profile.gap_length = 10.0;
  profile.shaft_width_ratio = 0.25;
  profile.shaft_before_handle = true;
  return profile;
}
}  // namespace

TEST(ScrewdriverClassifierTest, AcceptsScrewdriverAndCalculatesGeometry) {
  const ScrewdriverClassifier classifier;
  const Detection detection = classifier.classify(
      valid_candidate(), valid_profile(), ScrewdriverParams{});

  EXPECT_TRUE(detection.is_screwdriver);
  EXPECT_TRUE(detection.reject_reason.empty());
  EXPECT_EQ(detection.tip, cv::Point2f(50.0f, 10.0f));
  EXPECT_EQ(detection.handle_center, cv::Point2f(50.0f, 95.0f));
  EXPECT_EQ(detection.direction, cv::Point2f(0.0f, -1.0f));
}

TEST(ScrewdriverClassifierTest, RejectsCandidateOutsideAspectRatioRange) {
  Candidate candidate = valid_candidate();
  candidate.aspect_ratio = 3.0;

  const ScrewdriverClassifier classifier;
  const Detection detection =
      classifier.classify(candidate, valid_profile(), ScrewdriverParams{});

  EXPECT_FALSE(detection.is_screwdriver);
  EXPECT_EQ(detection.reject_reason, "aspect ratio 3.0 not in 4.0-20.0");
}

TEST(ScrewdriverClassifierTest, RejectsCandidateWithoutShaft) {
  ProfileResult profile = valid_profile();
  profile.has_shaft = false;

  const ScrewdriverClassifier classifier;
  const Detection detection =
      classifier.classify(valid_candidate(), profile, ScrewdriverParams{});

  EXPECT_FALSE(detection.is_screwdriver);
  EXPECT_EQ(detection.reject_reason, "no shaft found");
}

TEST(ScrewdriverClassifierTest, TipDirectionFollowsShaftPosition) {
  ProfileResult profile = valid_profile();
  profile.shaft_before_handle = false;

  const ScrewdriverClassifier classifier;
  const Detection detection =
      classifier.classify(valid_candidate(), profile, ScrewdriverParams{});

  EXPECT_TRUE(detection.is_screwdriver);
  EXPECT_EQ(detection.tip, cv::Point2f(50.0f, 110.0f));
  EXPECT_EQ(detection.direction, cv::Point2f(0.0f, 1.0f));
}
