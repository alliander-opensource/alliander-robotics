// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <memory>

#include "qbhand_simulation/joint_state_simulator.hpp"

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  std::shared_ptr<qbhand_simulation::JointStateSimulator> node =
      std::make_shared<qbhand_simulation::JointStateSimulator>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
