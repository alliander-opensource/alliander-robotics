# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

from pathlib import Path

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description() -> LaunchDescription:
    """Generate the qbhand simulation launch description.

    Returns:
        LaunchDescription: The launch description.

    Raises:
        FileNotFoundError: If the expanded hand URDF does not exist.
    """
    description_share = Path(get_package_share_directory("qbhand_description"))
    urdf_path = description_share / "urdf" / "qbhand.urdf"
    rviz_config = description_share / "rviz" / "qbhand.rviz"

    if not urdf_path.is_file():
        raise FileNotFoundError(
            f"Expanded hand URDF not found at {urdf_path}. Build qbhand_description first."
        )

    robot_description = urdf_path.read_text(encoding="utf-8")

    return LaunchDescription(
        [
            Node(
                package="robot_state_publisher",
                executable="robot_state_publisher",
                name="robot_state_publisher",
                parameters=[{"robot_description": robot_description}],
                remappings=[
                    ("joint_states", "/qbhand_simulator/joint_states"),
                    ("/tf", "/qbhand_simulator/tf"),
                    ("/tf_static", "/qbhand_simulator/tf_static"),
                ],
                output="screen",
            ),
            Node(
                package="qbhand_simulation",
                executable="qbhand_joint_state_simulator",
                name="qbhand_joint_state_simulator",
                parameters=[
                    {
                        "urdf_path": str(urdf_path),
                        "joint_states_topic": "/qbhand_simulator/joint_states",
                        "command_topic": "/gripper_controller/commands",
                        "full_stroke_duration": 1.1,
                        "initial_position_radians": 0.1236,
                        "current_limit_ma": 400,
                    }
                ],
                output="screen",
            ),
            Node(
                package="rviz2",
                executable="rviz2",
                arguments=["-d", str(rviz_config)],
                remappings=[
                    ("/tf", "/qbhand_simulator/tf"),
                    ("/tf_static", "/qbhand_simulator/tf_static"),
                ],
                output="screen",
            ),
        ]
    )
