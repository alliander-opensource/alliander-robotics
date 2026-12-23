# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from alliander_utilities.config_objects import QBSoftHand
from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.launch_utils import SKIP
from alliander_utilities.register import Register
from alliander_utilities.ros_utils import get_file_path
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import Node

TIMEOUT = 100

platform_arg = LaunchArgument("platform_config", "")


def launch_setup(context: LaunchContext) -> list:
    """Setup the launch description for the qb SoftHand controllers and simulation.

    Args:
        context (LaunchContext): The launch context.

    Returns:
        list: A list of actions to be executed in the launch description.
    """
    hand_config = QBSoftHand.from_str(platform_arg.string_value(context))
    sim = hand_config.simulation

    # In simulation mode (sim=True), spawn ros2_control controllers into Gazebo's
    # controller_manager, launch qbhand_joint_state_simulator, and connect
    # hld_server to it. In hardware/serial mode (-w / sim=False), skip the
    # Gazebo controllers and simulator so hld_server talks over USB serial.
    joint_state_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "joint_state_broadcaster",
            "--switch-timeout",
            str(TIMEOUT),
        ],
        namespace=hand_config.namespace,
    )

    gripper_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "gripper_controller",
            "--switch-timeout",
            str(TIMEOUT),
        ],
        namespace=hand_config.namespace,
    )

    virtual_gripper_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "virtual_gripper_controller",
            "--switch-timeout",
            str(TIMEOUT),
        ],
        namespace=hand_config.namespace,
    )

    # Relative topic/service names resolve under hand_config.namespace (e.g.
    # /qbsofthand/contacts bridged from Gazebo by alliander_gazebo's bridge_config).
    # Gains (Kp=0.3, Kd=0.0005, max_effort=0.25) are kept low to avoid oscillation
    # on the lightweight phalanx links at 200 Hz.
    hand_urdf = get_file_path("qbhand_description", ["urdf"], "qbhand.urdf")
    hand_simulator = Node(
        package="qbhand_simulation",
        executable="qbhand_joint_state_simulator",
        name="qbhand_joint_state_simulator",
        namespace=hand_config.namespace,
        parameters=[
            {
                "urdf_path": hand_urdf,
                "set_closure_service": "qbhand_sim/set_closure",
                "get_statistics_service": "qbhand_sim/get_statistics",
                "stop_service": "qbhand_sim/stop",
                "joint_states_topic": "qbhand_simulator/joint_states",
                "command_topic": "gripper_controller/commands",
                "position_command_topic": "virtual_gripper_controller/commands",
                "measured_joint_states_topic": "joint_states",
                "contact_topic": "contacts",
                "finger_stiffness": 0.3,
                "finger_damping": 0.0005,
                "max_finger_effort": 0.25,
                "effort_ramp_duration": 1.0,
                "full_stroke_duration": 1.1,
                "initial_position_radians": 0.1236,
                "publish_rate": 200.0,
                "current_limit_ma": 400,
                "use_sim_time": True,
            }
        ],
        output="screen",
    )

    # start_simulation_process=False prevents hld_server from spawning a second
    # standalone qbhand_simulation + RViz process when Gazebo is used.
    hand_server = Node(
        package="hld_server",
        executable="hld_server",
        namespace=hand_config.namespace,
        parameters=[
            {
                "simulation": sim,
                "start_simulation_process": False,
                "use_sim_time": sim,
            }
        ],
        output="screen",
    )

    return [
        Register.on_exit(joint_state_broadcaster_spawner, context) if sim else SKIP,
        Register.on_exit(gripper_controller_spawner, context) if sim else SKIP,
        Register.on_exit(virtual_gripper_controller_spawner, context)
        if sim
        else SKIP,
        Register.on_start(hand_simulator, context) if sim else SKIP,
        Register.on_start(hand_server, context),
    ]


def generate_launch_description() -> LaunchDescription:
    """Generate the launch description for the qb SoftHand controllers.

    Returns:
        LaunchDescription: The launch description.
    """
    return LaunchDescription(
        [
            platform_arg.declaration,
            OpaqueFunction(function=launch_setup),
        ]
    )
