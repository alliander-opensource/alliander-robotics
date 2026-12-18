// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <iostream>
#include <memory>

#include "HLDServer.hpp"
#include "SimulationLauncher.hpp"
#include "rclcpp/rclcpp.hpp"

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  int result = 0;

  try {
    SimulationLauncher sim_launcher;

    auto lld_node = std::make_shared<rclcpp::Node>("qbhand_lld_sim");
    lld_node->declare_parameter<bool>("simulation", false);
    lld_node->declare_parameter<bool>("start_simulation_process", true);
    const bool simulation = lld_node->get_parameter("simulation").as_bool();
    const bool start_simulation_process =
        lld_node->get_parameter("start_simulation_process").as_bool();
    if (simulation && start_simulation_process) {
      RCLCPP_INFO(lld_node->get_logger(), "Starting simulation...");
      if (!sim_launcher.start()) {
        throw std::runtime_error("Failed to start the simulation");
      }
    } else if (simulation) {
      RCLCPP_INFO(lld_node->get_logger(),
                  "Using the externally launched hand simulation.");
    }

    bool init_soft_hand = true;
    if (argc > 1) {
      if (argv[1] == std::string("--no_init")) {
        init_soft_hand = false;
      }
    }

    auto server = std::make_shared<HLDServer>(lld_node, init_soft_hand);
    RCLCPP_INFO(server->get_logger(), "HLD Server is running...");

    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(server);
    executor.add_node(lld_node);
    executor.spin();
  } catch (const std::exception& e) {
    std::cerr << "Error initializing HLD server: " << e.what() << std::endl;
    result = -1;
  }

  rclcpp::shutdown();
  return result;
}
