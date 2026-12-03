#ifndef USE_ORIENTATION_HPP
#define USE_ORIENTATION_HPP

#include <behaviortree_cpp/condition_node.h>

#include <geometry_msgs/msg/pose_stamped.hpp>

namespace alliander_nav2 {

class UseOrientation : public BT::ConditionNode {
 public:
  UseOrientation(const std::string& condition_name, const BT::NodeConfig& conf)
      : BT::ConditionNode(condition_name, conf) {}

  UseOrientation() = delete;

  BT::NodeStatus tick() override {
    geometry_msgs::msg::PoseStamped goal;
    if (!getInput("goal", goal)) {
      throw BT::RuntimeError(name() + ": bad port [goal]");
    }

    const auto& q = goal.pose.orientation;
    const auto q_length = std::sqrt(std::pow(q.x, 2) + std::pow(q.y, 2) +
                                    std::pow(q.z, 2) + std::pow(q.w, 2));

    // Use orientation if the quaternion is normalized (length close to 1):
    if (std::abs(q_length - 1) < 1e-6) {
      return BT::NodeStatus::SUCCESS;
    }
    return BT::NodeStatus::FAILURE;
  };

  static BT::PortsList providedPorts() {
    return {BT::InputPort<geometry_msgs::msg::PoseStamped>(
        "goal", "Destination pose to check")};
  }
};

}  // namespace alliander_nav2

#endif
