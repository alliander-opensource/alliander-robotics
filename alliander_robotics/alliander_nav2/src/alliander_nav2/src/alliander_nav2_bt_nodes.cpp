// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <behaviortree_cpp/bt_factory.h>

#include <bt_nodes/diagnostics_health_check.hpp>
#include <bt_nodes/use_orientation.hpp>

BT_REGISTER_NODES(factory) {
  factory.registerNodeType<alliander_nav2::UseOrientation>("UseOrientation");
  factory.registerNodeType<alliander_nav2::IsSystemHealthy>("IsSystemHealthy");
}
