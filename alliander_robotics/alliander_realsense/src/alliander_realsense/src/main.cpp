// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <iostream>
#include <rclcpp/rclcpp.hpp>
#include <string>
#include <vector>

#include "Detector.hpp"

std::int32_t main(std::int32_t argc, char** argv) {
  bool debug_enabled = false;
  std::vector<char*> ros_arguments{argv[0]};
  for (std::int32_t i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--debug") {
      debug_enabled = true;
    } else {
      ros_arguments.push_back(argv[i]);
    }
  }

  rclcpp::init(static_cast<std::int32_t>(ros_arguments.size()),
               ros_arguments.data());
  std::int32_t exit_code = 0;
  try {
    Detector application(debug_enabled);
    exit_code = application.run();
  } catch (const std::exception& error) {
    std::cerr << "Object detection failed: " << error.what() << std::endl;
    exit_code = 1;
  }
  rclcpp::shutdown();
  return exit_code;
}
