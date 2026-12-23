# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

from __future__ import annotations

import math
import typing
from dataclasses import dataclass, field
from typing import Annotated, List, Literal, Union

from mashumaro.mixins.json import DataClassJSONMixin
from mashumaro.types import Discriminator


def link(
    parent_platform: Platform,
    child_platform: Platform,
    parent_link: str = "",
    child_link: str = "",
) -> None:
    """Create a parent-child relationship between two platforms.

    Args:
        parent_platform (Platform): platform that is the parent in the TF relation.
        child_platform (Platform): platform that is the child in the TF relaiton.
        parent_link (str): parent's link name where the connection is made.
        child_link (str): child's link name where the connection is made.
    """
    # Add parent to child:
    child_platform.parent.namespace = parent_platform.namespace
    child_platform.parent.link = (
        parent_link if parent_link else parent_platform.default_link_to_child()
    )
    child_platform.parent.connects_to = (
        child_link if child_link else child_platform.default_link_to_parent()
    )

    # Add child to parent:
    child = Child()
    child.platform_type = type(child_platform).__name__
    child.namespace = child_platform.namespace
    child.link = child_link if child_link else child_platform.default_link_to_parent()
    child.connects_to = (
        parent_link if parent_link else parent_platform.default_link_to_child()
    )
    child.diagnostic_configs = child_platform.diagnostic_configs

    parent_platform.childs.append(child)


# Base classes:
@dataclass
class Config(DataClassJSONMixin):
    """Base class for all configuration dataclasses."""

    def to_str(self) -> str:
        """Convert the configuration to a string representation.

        Returns:
            str: The string representation of the configuration.
        """
        return str(self.to_json())

    @classmethod
    def from_str(cls, data: str) -> typing.Self:
        """Create a configuration object from a string representation.

        Args:
            data (str): The string representation of the configuration.

        Returns:
            typing.Self: The configuration object.
        """
        return cls.from_json(data)


@dataclass
class Parent(Config):
    """Class representing a parent platform.

    Attributes:
        namespace (str): namespace of the parent platform.
        link (str): link name of the parent platform that connects to a child.
        connects_to (str): child platform to connect to.
    """

    namespace: str = ""
    link: str = ""
    connects_to: str = ""


@dataclass
class Child(Config):
    """Class representing a child platform.

    Attributes:
        platform_type (str): type of platform (e.g. Arm, Vehicle, etc.).
        namespace (str): namespace of the child platform.
        link (str): link name of the child platform that connects to the parent.
        connects_to (str): parent platform to connect to.
        diagnostic_configs (list[DiagnosticConfig]): configs for diagnostics topics.
    """

    platform_type: str = ""
    namespace: str = ""
    link: str = ""
    connects_to: str = ""
    diagnostic_configs: list[DiagnosticConfig] = field(default_factory=list)


@dataclass
class DiagnosticConfig(Config):
    """Configuration for a diagnostics topic.

    Attributes:
        name (str): Name of the diagnostic, used to make the status name unique within a platform.
            Defaults to msg_type when empty.
        msg_type (Literal["gps", "imu", "point_cloud", "compressed_image", "costmap"]): Kind of diagnostic, selecting the message type and checks in the diagnostics node.
            One of "gps", "imu", "point_cloud", "compressed_image", "costmap".
        topic (str): Topic to subscribe to, relative to the platform namespace.
        warning_timeout (int): Timeout in ms before transitioning to a WARN status.
        error_timeout (int): Timeout in ms before transitioning to a ERROR status.
        stale_timeout (int): Timeout in ms before transitioning to a STALE status.
        qos (Literal["SensorData", "Reliable"]): QoS settings for topic (large messages need QoS.Reliable).
    """

    name: str = ""
    msg_type: Literal["gps", "imu", "point_cloud", "compressed_image", "costmap"] = (
        "gps"
    )
    topic: str = ""
    warning_timeout: int = 100
    error_timeout: int = 1000
    stale_timeout: int = 5000
    qos: Literal["SensorData", "Reliable"] = "SensorData"


# General platform definition:
@dataclass
class Platform(Config):
    """Base class for all platforms.

    Attributes:
        name (str): Name of the platform.
        position (tuple): 3D position coordinates (x, y, z).
        orientation (tuple): 3D orientation in degrees (roll, pitch, yaw).
        namespace (str): Namespace for the platform.
        platform_type (str): Type identifier for the platform.
        simulation (bool): Whether the platform is running in simulation.
        diagnostic_config (DiagnosticConfig): Diagnostics of the platform's main topic, disabled when its topic is empty.
        parent (Parent): Parent platform configuration.
        childs (list[Child]): List of child platform configurations.
        initialized (bool): Whether the platform has been initialized.
    """

    name: str
    position: tuple = (0, 0, 0)
    orientation: tuple = (0, 0, 0)
    namespace: str = ""
    platform_type: str = ""
    simulation: bool = True

    diagnostic_config: DiagnosticConfig = field(default_factory=DiagnosticConfig)

    parent: Parent = field(default_factory=Parent)
    childs: list[Child] = field(default_factory=list[Child])

    initialized: bool = False

    @property
    def diagnostic_configs(self) -> list[DiagnosticConfig]:
        """All diagnostics to monitor for this platform.

        Returns:
            list[DiagnosticConfig]: The enabled diagnostic configurations.
        """
        return [self.diagnostic_config] if self.diagnostic_config.topic else []

    def __post_init__(self) -> None:
        """Initialize the platform configuration."""
        if self.initialized:
            return
        self.orientation = tuple(map(math.radians, self.orientation))
        if not self.namespace:
            self.namespace = self.name
        if not self.parent.connects_to:
            self.parent.connects_to = self.default_link_to_parent()
        self.initialized = True

    def package(self) -> str:
        """Get the package name for the platform.

        Returns:
            str: The package name.
        """
        match self.name:
            case "panther" | "lynx":
                return "alliander_husarion"
            case _:
                return f"alliander_{self.name}"

    def default_link_to_parent(self) -> str:
        """Get the default link used to connect to a parent platform.

        Returns:
            str: The link name.
        """
        match self.name:
            case "panther" | "lynx":
                return "odom"
            case _:
                return (
                    "base_link"
                    if self.parent.namespace or not self.simulation
                    else "world"
                )

    def default_link_to_child(self) -> str:
        """Get the default link used to connect to a child platform.

        Returns:
            str: The link name.

        Raises:
            ValueError: If the platform name is unknown.
        """
        match self.name:
            case "panther" | "lynx":
                return "base_link"
            case "franka":
                return "fr3_hand"
            case "ur":
                return "wrist_3_link"
            case "ewellix":
                return "lift_mount"
            case "wibotic":
                return "wibotic_station_base_link"
            case _:
                raise ValueError(
                    f"No link_to_child for unknown platform name: {self.name}"
                )


# Tools:
@dataclass
class Nav2Config(Config):
    """Configuration for Nav2 on a vehicle platform.

    Attributes:
        collision_monitor (bool): Whether to enable collision monitoring.
        slam (bool): Whether to enable SLAM.
        navigation (bool): Whether to enable navigation.
        manager (bool): Whether to enable the nav2_manager, which uses the Simple Commander API.
        gps (bool): Whether to enable GPS integration.
        docking (bool): Whether to enable docking.
        docking_staging_offset (float): Staging offset for docking.
        docking_final_offset (float): Final offset for docking.
        controller (Literal["dwb", "graceful_motion", "mppi", "pure_pursuit", "rotation_shim", "vector_pursuit"]): Navigation controller type to use.
        map (Literal["simulation_map", "ipkw", "ipkw_buiten"]): Map to use for navigation.
        window_size (int): Window size parameter.
        costmap_diagnostic (DiagnosticConfig): Diagnostics of the global costmap, monitored when navigation is enabled.
    """

    collision_monitor: bool = False
    slam: bool = False
    navigation: bool = False
    manager: bool = True
    gps: bool = False
    docking: bool = False
    docking_staging_offset: float = -1.0
    docking_final_offset: float = -0.4
    controller: Literal[
        "dwb",
        "graceful_motion",
        "mppi",
        "pure_pursuit",
        "rotation_shim",
        "vector_pursuit",
    ] = "mppi"
    map: Literal["simulation_map", "ipkw", "ipkw_buiten"] = "simulation_map"
    window_size: int = 10
    costmap_diagnostic: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="costmap",
            msg_type="costmap",
            topic="global_costmap/costmap_raw",
            warning_timeout=1000,
            error_timeout=3000,
            stale_timeout=10000,
            qos="Reliable",
        )
    )


@dataclass
class MoveitConfig(Config):
    """Configuration for MoveIt on an arm platform.

    Attributes:
        load_rviz_motion_planning_plugin (bool): Whether to load the RViz motion planning plugin.
    """

    load_rviz_motion_planning_plugin: bool = False


@dataclass
class NtripConfig(Config):
    """Configuration for NTRIP client.

    Attributes:
        use_https (bool): Whether to use HTTPS.
        host (str): URL of the NTRIP client.
        port (int): Port of the NTRIP client.
        mountpoint (str): Mountpoint for the NTRIP client.
        username (str): Username for the NTRIP client.
        password (str): Password for the NTRIP client.
    """

    use_https: bool = True
    host: str = "ntrip.kadaster.nl"
    port: int = 443
    mountpoint: str = "APEL00NLD0"
    username: str = "user"
    password: str = "pass"


@dataclass
class BehaviorTreeConfig(Config):
    """Configuration for a Behavior Tree.

    Attributes:
        tree (Literal["Empty", "PatrolAndCharge"]): Which behavior tree to load.
    """

    tree: Literal["Empty", "PatrolAndCharge"] = "Empty"


# Platforms:
@dataclass
class Apriltag(Platform):
    """Configuration for an Apriltag.

    Attributes:
        platform_type (str): Type identifier for the platform.
        id (int): ID of the AprilTag.
        size (float): Size of the AprilTag in meters.
        thickness (float): Thickness of the AprilTag in meters.
        publish_topic (str): Topic to publish the detected poses to.
        child_frame (str): Optional child frame of the AprilTag.
        child_frame_position (tuple): Position of the child frame relative to the AprilTag.
        child_frame_orientation (tuple): Orientation of the child frame relative to the AprilTag.
    """

    platform_type: str = "Apriltag"
    id: int = 0
    size: float = 0.14
    thickness: float = 0.001
    publish_topic: str = ""
    child_frame: str = ""
    child_frame_position: tuple = (0, 0, 0)
    child_frame_orientation: tuple = (0, 0, 0)


@dataclass
class ChargingStation(Platform):
    """Configuration for a ChargingStation platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
    """

    platform_type: str = "ChargingStation"


@dataclass
class Gripper(Platform):
    """Configuration for a Gripper platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        ip_address (str): IP address of the gripper.
        port (int): Port number of the gripper.
    """

    platform_type: str = "Gripper"
    ip_address: str = "192.168.1.11"
    port: int = 502


@dataclass
class QBSoftHand(Platform):
    """Configuration for a qb SoftHand connected over USB serial.

    Attributes:
        platform_type (str): Type identifier for the platform.
        device_name (str): Serial device path for the hand.
        baud_rate (int): Serial communication speed in bits per second.
    """

    platform_type: str = "QBSoftHand"
    device_name: str = "/dev/ttyACM0"
    baud_rate: int = 19200

    @typing.override
    def default_link_to_parent(self) -> str:
        """Return the root link used to attach the hand to a parent.

        Returns:
            str: The root link.
        """
        return "root_link"


@dataclass
class Arm(Platform):
    """Configuration for an Arm platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        gripper (bool): Whether the arm has a gripper attached.
        moveit (bool) : Whether to enable MoveIt motion planning.
        movement (Literal["", "wave"]): Movement to execute.
        ip_address (str): IP address of the arm controller.
        moveit_config (MoveitConfig): MoveIt configuration settings.
    """

    platform_type: str = "Arm"
    gripper: bool = False
    moveit: bool = False
    movement: Literal["", "wave"] = ""
    ip_address: str = "10.15.20.4"

    moveit_config: MoveitConfig = field(default_factory=MoveitConfig)


@dataclass
class Vehicle(Platform):
    """Configuration for a Vehicle platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        e_stop_initial_state (bool): Initial state of the emergency stop.
        charging_receiver (bool): Whether the vehicle has a charging receiver.
        nav2_config (Nav2Config): Nav2 configuration settings.
        bt_config (BehaviorTreeConfig): Behavior Tree configuration settings.
    """

    platform_type: str = "Vehicle"
    e_stop_initial_state: bool = True
    charging_receiver: bool = False
    nav2_config: Nav2Config = field(default_factory=Nav2Config)
    bt_config: BehaviorTreeConfig = field(default_factory=BehaviorTreeConfig)

    @property
    def diagnostic_configs(self) -> list[DiagnosticConfig]:
        """All diagnostics to monitor for this vehicle, including Nav2's.

        Returns:
            list[DiagnosticConfig]: The enabled diagnostic configurations.
        """
        configs = super().diagnostic_configs
        if self.nav2_config.navigation:
            configs.append(self.nav2_config.costmap_diagnostic)
        return configs

    @property
    def nav2(self) -> bool:
        """Boolean that indicates whether any Nav2 features are enabled.

        Returns:
            bool: True if any Nav2 features are enabled, False otherwise.
        """
        return any(
            [
                # self.nav2_config.collision_monitor,
                self.nav2_config.slam,
                self.nav2_config.navigation,
            ]
        )

    @property
    def behavior(self) -> bool:
        """Boolean indicating whether a Behavior Tree is added.

        Returns:
            bool: True if a Behavior Tree is added, False otherwise.
        """
        return self.bt_config.tree != "Empty"


@dataclass
class Camera(Platform):
    """Configuration for a Camera platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        simulate_high_resolution (bool): Whether to simulate high resolution (RGB only) or full RGBD on lower resolutions.
        diagnostic_config (DiagnosticConfig): diagnostics config for the compressed color image topic.
    """

    platform_type: str = "Camera"
    simulate_high_resolution: bool = False
    diagnostic_config: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="camera",
            msg_type="compressed_image",
            topic="color/image/compressed",
            warning_timeout=1000,
            error_timeout=3000,
            stale_timeout=10000,
        )
    )


@dataclass
class ThermalCamera(Platform):
    """Configuration for a ThermalCamera platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        diagnostic_config (DiagnosticConfig): diagnostics config for the compressed thermal image topic.
    """

    platform_type: str = "ThermalCamera"
    diagnostic_config: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="thermal_camera",
            msg_type="compressed_image",
            topic="thermal/image/compressed",
            warning_timeout=1000,
            error_timeout=3000,
            stale_timeout=10000,
        )
    )


@dataclass
class Lidar(Platform):
    """Configuration for a Lidar platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        ip_address (str): IP address of the Lidar sensor.
        ip_udp_destination (str): Destination IP address for Lidar data.
        diagnostic_config (DiagnosticConfig): diagnostics config for the pointcloud topic.
    """

    platform_type: str = "Lidar"
    ip_address: str = "10.15.20.5"
    ip_udp_destination: str = "10.15.20.3"
    diagnostic_config: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="lidar",
            msg_type="point_cloud",
            topic="scan/points",
            warning_timeout=500,
            error_timeout=2000,
            stale_timeout=5000,
        )
    )


@dataclass
class Beamagine(Platform):
    """Configuration for a Beamagine platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
    """

    platform_type: str = "Beamagine"


@dataclass
class GPS(Platform):
    """Configuration for a GPS platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        usb_device (str): USB serial name (e.g. PANTHER), to be set by the ublox_serial.py script.
        operation_mode (Literal["fb_base", "fb_rover", "mb_base", "mb_rover", "rover"]): Operation mode of the GPS receiver.
        device_family (Literal["F9P", "F9R", "X20P"]): U-Blox chip device family.
        ntrip_config (NtripConfig): NTRIP configuration for the GPS platform.
        diagnostic_config (DiagnosticConfig): diagnostics config for the GPS fix topic.
    """

    platform_type: str = "GPS"
    usb_device: str = ""
    operation_mode: Literal["fb_base", "fb_rover", "mb_base", "mb_rover", "rover"] = (
        "rover"
    )
    device_family: Literal["F9P", "F9R", "X20P"] = "X20P"

    ntrip_config: NtripConfig = field(default_factory=NtripConfig)
    diagnostic_config: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="gps",
            msg_type="gps",
            topic="gps/fix",
            warning_timeout=500,
            error_timeout=2000,
            stale_timeout=5000,
        )
    )


@dataclass
class IMU(Platform):
    """Configuration for an IMU platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
        usb_device (str): USB device path, e.g. /dev/imu.
        diagnostic_config (DiagnosticConfig): diagnostics config for the IMU topic.
    """

    platform_type: str = "IMU"
    usb_device: str = "/dev/imu"

    diagnostic_config: DiagnosticConfig = field(
        default_factory=lambda: DiagnosticConfig(
            name="imu",
            msg_type="imu",
            topic="imu/data",
            warning_timeout=200,
            error_timeout=2000,
            stale_timeout=5000,
        )
    )


@dataclass
class Lift(Platform):
    """Configuration for a Lift platform.

    Attributes:
        platform_type (str): Type identifier for the platform.
    """

    platform_type: str = "Lift"


# Configurations containing lists of platforms:
@dataclass
class PlatformList(Config):
    """Base class for configurations containing lists of platforms.

    Attributes:
        platforms (list[Platform]): List of platform configurations.
    """  # noqa: DOC605

    platforms: List[
        Annotated[
            Union[
                Platform,
                Apriltag,
                Arm,
                Vehicle,
                Camera,
                ChargingStation,
                GPS,
                Gripper,
                QBSoftHand,
                IMU,
                Lidar,
                Lift,
                ThermalCamera,
                Beamagine,
            ],
            Discriminator(field="platform_type", include_supertypes=True),
        ]
    ] = field(default_factory=list)


@dataclass
class SimulatorConfig(Config):
    """Configuration for the simulator.

    Attributes:
        load_ui (bool): Whether to load the simulator UI.
        world (str): World file to load in the simulator.
    """

    load_ui: bool = False
    world: str = "empty.sdf"


@dataclass
class VisualizationConfig(Config):
    """Configuration for visualization tools.

    Attributes:
        rviz (bool): Whether to enable RViz visualization.
        vizanti (bool): Whether to enable Vizanti visualization.
        gui (bool): Whether to enable GUI.
    """

    rviz: bool = True
    vizanti: bool = False
    gui: bool = False
