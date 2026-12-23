// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once

#include <memory>
#include <string>

#include "DetectorParams.hpp"
#include "IObjectDetection.hpp"

/**
 * @brief Creates the configured object-detection implementation.
 */
class ObjectDetectionFactory {
 public:
  /**
   * @brief Create a factory using the supplied detector configuration.
   *
   * @param params Configuration used when creating object detectors. It must
   * remain alive for the lifetime of this factory.
   */
  explicit ObjectDetectionFactory(const DetectorParams& params);

  /**
   * @brief Create an object-detection implementation for the given object name.
   *
   * @param object_name name of the object to detect (e.g., "human" or
   * "screwdriver").
   * @return pointer to the created IObjectDetection implementation, or nullptr
   * if the object name is unsupported.
   */
  std::unique_ptr<IObjectDetection> create_detection(
      const std::string& object_name) const;

 private:
  /** @brief Configuration used by created detectors. */
  const DetectorParams& params_;
};
