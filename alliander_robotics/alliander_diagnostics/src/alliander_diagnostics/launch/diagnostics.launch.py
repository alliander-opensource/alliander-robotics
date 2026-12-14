# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from alliander_utilities.config_objects import PlatformList
from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.register import Register
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import Node, SetParameter

platform_list_arg = LaunchArgument("platform_list", "")
use_sim_time_arg = LaunchArgument("use_sim_time", "")


def launch_setup(context: LaunchContext) -> list:
    """Setup the launch description for the diagnostic nodes.

    Args:
        context (LaunchContext): The launch context.

    Returns:
        list: A list of actions to be executed in the launch description.

    Raises:
        ValueError: If two diagnostics resolve to the same module name.
    """
    platforms = PlatformList.from_str(platform_list_arg.string_value(context)).platforms

    parameters: dict[str, str | int | list[str]] = {
        "modules": [""],  # Always set, so the diagnostics node does not abort
    }

    for platform in platforms:
        for config in platform.diagnostic_configs:
            module = f"{platform.namespace}_{config.name or config.msg_type}"
            if module in parameters["modules"]:
                raise ValueError(f"Duplicate diagnostics module '{module}'.")

            parameters["modules"].append(module)
            parameters[f"{module}.name"] = config.name
            parameters[f"{module}.msg_type"] = config.msg_type
            parameters[f"{module}.hardware_id"] = platform.namespace
            parameters[f"{module}.topic"] = f"/{platform.namespace}/{config.topic}"
            parameters[f"{module}.warning_timeout"] = config.warning_timeout
            parameters[f"{module}.error_timeout"] = config.error_timeout
            parameters[f"{module}.stale_timeout"] = config.stale_timeout
            parameters[f"{module}.qos"] = config.qos

    diagnostics_node = Node(
        package="alliander_diagnostics",
        executable="alliander_diagnostics_node",
        name="diagnostics",
        parameters=[parameters],
    )

    use_sim_time = use_sim_time_arg.bool_value(context)

    return [
        SetParameter(name="use_sim_time", value=use_sim_time),
        Register.on_start(diagnostics_node, context),
    ]


def generate_launch_description() -> LaunchDescription:
    """Generate the launch description.

    Returns:
        LaunchDescription: The launch description.
    """
    return LaunchDescription(
        [
            platform_list_arg.declaration,
            use_sim_time_arg.declaration,
            OpaqueFunction(function=launch_setup),
        ]
    )
