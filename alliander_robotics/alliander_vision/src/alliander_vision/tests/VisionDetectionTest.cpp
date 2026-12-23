// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <opencv2/imgproc.hpp>

#include "HumanDetection.hpp"
#include "ObjectDetectionFactory.hpp"
#include "ScrewdriverDetection.hpp"

TEST(ObjectDetectionFactoryTest, CreatesSupportedDetectors) {
  const DetectorParams params;
  const ObjectDetectionFactory factory(params);

  const std::unique_ptr<IObjectDetection> human =
      factory.create_detection("human");
  const std::unique_ptr<IObjectDetection> screwdriver =
      factory.create_detection("screwdriver");

  ASSERT_NE(human, nullptr);
  ASSERT_NE(screwdriver, nullptr);
}

TEST(ObjectDetectionFactoryTest, ReturnsNullForUnsupportedObject) {
  const DetectorParams params;
  const ObjectDetectionFactory factory(params);

  EXPECT_EQ(factory.create_detection("unknown"), nullptr);
  EXPECT_EQ(factory.create_detection(""), nullptr);
}

TEST(HumanDetectionTest, WaitsForThreeFramesBeforeDetectingMotion) {
  HumanDetection detector;
  cv::Mat background = cv::Mat::zeros(120, 160, CV_8UC3);
  cv::Mat bright_object = background.clone();
  cv::rectangle(bright_object, cv::Rect(40, 30, 70, 60),
                cv::Scalar(255, 255, 255), cv::FILLED);
  cv::Mat dim_object = background.clone();
  cv::rectangle(dim_object, cv::Rect(40, 30, 70, 60), cv::Scalar(150, 150, 150),
                cv::FILLED);

  EXPECT_TRUE(detector.detect(background).empty());
  EXPECT_TRUE(detector.detect(bright_object).empty());

  const std::vector<cv::Rect> regions = detector.detect(dim_object);

  ASSERT_EQ(regions.size(), 1U);
  EXPECT_GE(regions.front().area(), 500);
  EXPECT_TRUE(regions.front().contains(cv::Point(75, 60)));
}

TEST(HumanDetectionTest, IgnoresUnchangedFramesAndResetsForNewFrameSize) {
  HumanDetection detector;
  const cv::Mat unchanged = cv::Mat::zeros(100, 120, CV_8UC1);

  EXPECT_TRUE(detector.detect(unchanged).empty());
  EXPECT_TRUE(detector.detect(unchanged).empty());
  EXPECT_TRUE(detector.detect(unchanged).empty());

  const cv::Mat different_size = cv::Mat::zeros(80, 90, CV_8UC1);
  EXPECT_TRUE(detector.detect(different_size).empty());
  EXPECT_TRUE(detector.detect(different_size).empty());
  EXPECT_TRUE(detector.detect(different_size).empty());
}
