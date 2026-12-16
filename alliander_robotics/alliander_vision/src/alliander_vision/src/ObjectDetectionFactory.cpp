// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "ObjectDetectionFactory.hpp"

#include "HumanDetection.hpp"
#include "ScrewdriverDetection.hpp"

ObjectDetectionFactory::ObjectDetectionFactory(const DetectorParams& params)
    : params_(params) {}

std::unique_ptr<IObjectDetection> ObjectDetectionFactory::create_detection(
    const std::string& object_name) const {
  if (object_name == "human") {
    return std::make_unique<HumanDetection>();
  }
  if (object_name == "screwdriver") {
    return std::make_unique<ScrewdriverDetection>(params_);
  }
  return nullptr;
}
