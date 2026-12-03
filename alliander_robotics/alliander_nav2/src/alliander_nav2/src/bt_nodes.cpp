#include <behaviortree_cpp/bt_factory.h>

#include <bt_nodes/use_orientation.hpp>

BT_REGISTER_NODES(factory) {
  factory.registerNodeType<alliander_nav2::UseOrientation>("UseOrientation");
}
