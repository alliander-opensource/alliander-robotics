# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.register import Register
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import Node

namespace_arg = LaunchArgument("namespace", "realsense")
base_frame_arg = LaunchArgument("base_frame", "map")
camera_frame_arg = LaunchArgument(
    "camera_frame", "realsense/camera_color_optical_frame"
)
debug_arg = LaunchArgument("debug", True)


def launch_setup(context: LaunchContext) -> list:
    """Create the object detection node using the configured camera topics.

    Args:
        context (LaunchContext): The current launch context.

    Returns:
        list: The registered object detection node.
    """
    object_detection = Node(
        package="alliander_vision",
        executable="object_detection",
        name="object_detection",
        namespace=namespace_arg.string_value(context),
        parameters=[
            {
                "base_frame": base_frame_arg.string_value(context),
                "camera_frame": camera_frame_arg.string_value(context),
            }
        ],
        arguments=["--debug"] if debug_arg.bool_value(context) else [],
        output="screen",
    )
    return [Register.on_start(object_detection, context)]


def generate_launch_description() -> LaunchDescription:
    """Generate the launch description.

    Returns:
        LaunchDescription: The vision launch description.
    """
    return LaunchDescription(
        [
            namespace_arg.declaration,
            base_frame_arg.declaration,
            camera_frame_arg.declaration,
            debug_arg.declaration,
            OpaqueFunction(function=launch_setup),
        ]
    )
