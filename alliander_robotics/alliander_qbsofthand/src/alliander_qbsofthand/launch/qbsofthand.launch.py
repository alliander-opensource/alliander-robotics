# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from alliander_utilities.config_objects import QBSoftHand
from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.launch_utils import static_tf_node
from alliander_utilities.register import Register
from alliander_utilities.ros_utils import get_file_path, get_robot_description
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import Node

platform_arg = LaunchArgument("platform_config", "")


def launch_setup(context: LaunchContext) -> list:
    """Launch the hand description and server using its USB serial config."""
    platform_config = platform_arg.string_value(context)
    if platform_config:
        hand_config = QBSoftHand.from_str(platform_config)
    else:
        hand_config = QBSoftHand("qbsofthand", simulation=False)

    xacro_path = get_file_path(
        "qbhand_description", ["urdf"], "qbhand.urdf.xacro"
    )
    robot_description = get_robot_description(
        xacro_path, {"namespace": hand_config.namespace}
    )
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

    hand_server = Node(
        package="hld_server",
        executable="hld_server",
        namespace=hand_config.namespace,
        parameters=[
            {
                "simulation": hand_config.simulation,
            }
        ],
    )
    hand_initializer = Node(
        package="alliander_qbsofthand",
        executable="initialize_hand.py",
        namespace=hand_config.namespace,
        parameters=[
            {"device_name": hand_config.device_name},
            {"baud_rate": hand_config.baud_rate},
        ],
    )
    return [
        Register.on_start(state_publisher, context),
        Register.on_start(static_tf, context),
        Register.on_start(hand_server, context),
        Register.on_start(hand_initializer, context),
    ]


def generate_launch_description() -> LaunchDescription:
    """Generate the qb SoftHand launch description."""
    return LaunchDescription(
        [platform_arg.declaration, OpaqueFunction(function=launch_setup)]
    )
