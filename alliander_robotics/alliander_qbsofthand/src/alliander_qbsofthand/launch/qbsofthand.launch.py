# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from alliander_utilities.config_objects import QBSoftHand
from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.launch_utils import static_tf_node
from alliander_utilities.register import Register, RegisteredLaunchDescription
from alliander_utilities.ros_utils import get_file_path, get_robot_description
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import Node

platform_arg = LaunchArgument("platform_config", "")


def launch_setup(context: LaunchContext) -> list:
    """Launch the hand description, controllers, and server.

    Args:
        context (LaunchContext): The launch context.

    Returns:
        list: The launch actions.
    """
    platform_config = platform_arg.string_value(context)
    if platform_config:
        hand_config = QBSoftHand.from_str(platform_config)
    else:
        hand_config = QBSoftHand("qbsofthand", simulation=True)

    xacro_path = get_file_path("qbhand_description", ["urdf"], "qbhand.urdf.xacro")
    # In simulation (use_sim=true), qbhand.urdf.xacro enables gz_ros2_control,
    # simplified phalanx collisions with /<namespace>/contacts sensors, and
    # disables URDF mimic/self_collide so Gazebo controllers can drive joints.
    # When standalone (no parent link), parent="world" fixes root_link in Gazebo.
    robot_description = get_robot_description(
        xacro_path,
        {
            "namespace": hand_config.namespace,
            "use_sim": str(hand_config.simulation).lower(),
            "parent": "" if hand_config.parent.link else "world",
        },
    )
    # frame_prefix namespaces TF links while keeping internal URDF joint names
    # (qbhand_*) aligned with qbhand_controllers.yaml and qbhand.urdf.
    state_publisher = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        name="state_publisher",
        namespace=hand_config.namespace,
        parameters=[
            robot_description,
            {"frame_prefix": f"{hand_config.namespace}/"},
            {"use_sim_time": hand_config.simulation},
        ],
    )

    parent = hand_config.parent
    static_tf = static_tf_node(
        parent_frame=f"{parent.namespace}/{parent.link}" if parent.link else "map",
        child_frame=f"{hand_config.namespace}/root_link",
        position=hand_config.position,
        orientation=hand_config.orientation,
    )

    controllers = RegisteredLaunchDescription(
        get_file_path("alliander_qbsofthand", ["launch"], "controllers.launch.py"),
        launch_arguments={"platform_config": hand_config.to_str()},
    )

    return [
        Register.on_start(state_publisher, context),
        Register.on_start(static_tf, context),
        Register.group(controllers, context),
    ]


def generate_launch_description() -> LaunchDescription:
    """Generate the qb SoftHand launch description.

    Returns:
        LaunchDescription: The launch description.
    """
    return LaunchDescription(
        [platform_arg.declaration, OpaqueFunction(function=launch_setup)]
    )
