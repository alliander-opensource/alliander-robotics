# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0


from alliander_utilities.adapted_yaml import AdaptedYaml
from alliander_utilities.config_objects import Vehicle
from alliander_utilities.launch_argument import LaunchArgument
from alliander_utilities.launch_utils import SKIP
from alliander_utilities.register import Register
from alliander_utilities.ros_utils import get_file_path
from launch import LaunchContext, LaunchDescription
from launch.actions import OpaqueFunction
from launch_ros.actions import LifecycleNode, Node, SetParameter, SetRemap

platform_arg = LaunchArgument("platform_config", "")


def launch_setup(context: LaunchContext) -> list:  # noqa: PLR0912, PLR0915
    """The launch setup.

    Args:
        context (LaunchContext): The launch context.

    Returns:
        list: The actions to start.

    Raises:
        ValueError: If GPS is enabled but no GPS is child of vehicle.
    """
    vehicle_config = Vehicle.from_str(platform_arg.string_value(context))
    namespace_vehicle = vehicle_config.namespace
    nav2 = vehicle_config.nav2_config

    # Extract lidar and gps namespaces from childs. The first found will be used:
    namespace_gps = ""
    namespace_lidar = ""
    namespace_imu = ""
    for child in vehicle_config.childs:
        if child.platform_type == "Lidar" and not namespace_lidar:
            namespace_lidar = child.namespace
        if child.platform_type == "GPS" and not namespace_gps:
            namespace_gps = child.namespace
        if child.platform_type == "IMU" and not namespace_imu:
            namespace_imu = child.namespace
    # if no external IMU is found, use the vehicle's internal IMU
    if not namespace_imu:
        namespace_imu = namespace_vehicle

    # Define configuration:
    lifecycle_nodes_names = []
    use_map_localization = True
    plugins = ["static_layer", "obstacle_layer", "keepout_filter", "inflation_layer"]

    if nav2.collision_monitor:
        lifecycle_nodes_names.append("collision_monitor")
    if nav2.slam:
        lifecycle_nodes_names.append("slam_toolbox")
        use_map_localization = False
    if nav2.docking:
        lifecycle_nodes_names.append("docking_server")
    if nav2.gps:
        if not namespace_gps:
            raise ValueError("Namespace for GPS must be provided when using GPS.")
        use_map_localization = False
    if nav2.navigation:
        if use_map_localization:
            lifecycle_nodes_names.extend(
                [
                    "map_server",
                    "amcl",
                ]
            )
        elif not nav2.slam:
            plugins.remove("static_layer")
        if nav2.gps:
            lifecycle_nodes_names.extend(["keepout_costmap_filter_info_server"])
        else:
            plugins.remove("keepout_filter")

        lifecycle_nodes_names.extend(
            [
                "controller_server",
                "planner_server",
                "behavior_server",
                "bt_navigator",
                "waypoint_follower",
            ]
        )

    # Define parameters:
    slam_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config"], "slam_params.yaml"),
        {
            "odom_frame": f"{namespace_vehicle}/odom",
            "base_frame": f"{namespace_vehicle}/base_footprint",
            "scan_topic": f"/{namespace_lidar}/scan",
        },
        root_key=namespace_vehicle,
    )

    amcl_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "amcl.yaml"),
        {
            "base_frame_id": f"{namespace_vehicle}/base_footprint",
            "odom_frame_id": f"{namespace_vehicle}/odom",
            "scan_topic": f"/{namespace_lidar}/scan",
        },
        root_key=namespace_vehicle,
    )

    ekf_global_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "ekf_global.yaml"),
        {
            "odom_frame": f"{namespace_vehicle}/odom",
            "base_link_frame": f"{namespace_vehicle}/base_footprint",
            "odom0": f"/{namespace_vehicle}/odometry/wheels",
            "odom1": f"/{namespace_vehicle}/odometry/gps",
            "imu0": f"/{namespace_imu}/imu/data",
        },
        root_key=namespace_vehicle,
    )

    navsat_transform_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "navsat_transform.yaml"),
        {},
        root_key=namespace_vehicle,
    )

    local_costmap_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "local_costmap.yaml"),
        {
            "global_frame": f"{namespace_vehicle}/odom",
            "robot_base_frame": f"{namespace_vehicle}/base_footprint",
            "rolling_window": (nav2.gps or nav2.slam),
            "width": 10,
            "height": 10,
            "plugins": plugins,
            "keepout_filter": {
                "filter_info_topic": f"/{namespace_vehicle}/keepout_costmap_filter_info",
            },
            "obstacle_layer": {
                "scan": {
                    "topic": f"/{namespace_lidar}/scan",
                    "obstacle_max_range": 10.0,
                    "raytrace_max_range": 10.0,
                }
            },
            "inflation_layer": {
                "inflation_radius": float(5),  # width / 2
            },
        },
        root_key=namespace_vehicle,
    )

    global_costmap_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "global_costmap.yaml"),
        {
            "robot_base_frame": f"{namespace_vehicle}/base_footprint",
            "rolling_window": nav2.gps,
            "width": nav2.window_size,
            "height": nav2.window_size,
            "plugins": plugins,
            "keepout_filter": {
                "filter_info_topic": f"/{namespace_vehicle}/keepout_costmap_filter_info",
            },
            "obstacle_layer": {
                "scan": {
                    "topic": f"/{namespace_lidar}/scan",
                    "obstacle_max_range": float(nav2.window_size),
                    "raytrace_max_range": float(nav2.window_size),
                }
            },
        },
        root_key=namespace_vehicle,
    )

    controller_server_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "controller_server.yaml"),
        {"odom_topic": f"/{namespace_vehicle}/odometry/filtered"},
        root_key=namespace_vehicle,
    )

    behavior_server_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "behavior_server.yaml"),
        {
            "local_frame": f"{namespace_vehicle}/odom",
            "robot_base_frame": f"{namespace_vehicle}/base_footprint",
        },
        root_key=namespace_vehicle,
    )

    follow_path_params = AdaptedYaml(
        get_file_path(
            "alliander_nav2",
            ["config", "nav2", "controllers"],
            f"{nav2.controller}.yaml",
        ),
        {
            "FollowPath": {
                "visualize": vehicle_config.simulation,
            }
        },
        root_key=namespace_vehicle,
    )

    bt_navigator_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "bt_navigator.yaml"),
        {
            "default_nav_to_pose_bt_xml": get_file_path(
                "alliander_nav2", ["config", "nav2"], "behavior_tree.xml"
            ),
            "robot_base_frame": f"{namespace_vehicle}/base_footprint",
            "odom_topic": f"/{namespace_vehicle}/odometry/filtered",
            "goal_updater_topic": f"/{namespace_vehicle}/updated_goal",
        },
        root_key=namespace_vehicle,
    )

    planner_server_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "planner_server.yaml"),
        {},
        root_key=namespace_vehicle,
    )

    collision_monitor_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "collision_monitor.yaml"),
        {
            "base_frame_id": f"{namespace_vehicle}/base_footprint",
            "odom_frame_id": f"{namespace_vehicle}/odom",
            "cmd_vel_in_topic": f"/{namespace_vehicle}/cmd_vel_raw",
            "cmd_vel_out_topic": f"/{namespace_vehicle}/cmd_vel_nav",
            "scan": {
                "topic": f"/{namespace_lidar}/scan",
            },
        },
        root_key=namespace_vehicle,
    )

    keepout_filter_info_server_params = AdaptedYaml(
        get_file_path(
            "alliander_nav2",
            ["config", "nav2"],
            "keepout_filter_info_server_params.yaml",
        ),
        {
            "filter_info_topic": f"/{namespace_vehicle}/keepout_costmap_filter_info",
            "mask_topic": f"/{namespace_vehicle}/keepout_filter_mask",
        },
        root_key=namespace_vehicle,
    )

    docking_server_params = AdaptedYaml(
        get_file_path("alliander_nav2", ["config", "nav2"], "docking_server.yaml"),
        {
            "base_frame": f"{namespace_vehicle}/base_link",
            "fixed_frame": f"{namespace_vehicle}/odom",
            "charging_dock": {
                "staging_x_offset": nav2.docking_staging_offset,
                "external_detection_translation_x": nav2.docking_final_offset,
            },
        },
        root_key=namespace_vehicle,
    )

    # Define lifecycle nodes:
    all_lifecycle_nodes = {}

    all_lifecycle_nodes["docking_server"] = LifecycleNode(
        package="opennav_docking",
        executable="opennav_docking",
        name="docking_server",
        parameters=[docking_server_params.file],
        namespace=namespace_vehicle,
        remappings=[("battery_state", "battery/battery_status")],
    )

    all_lifecycle_nodes["collision_monitor"] = LifecycleNode(
        package="nav2_collision_monitor",
        executable="collision_monitor",
        name="collision_monitor",
        parameters=[collision_monitor_params.file],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["slam_toolbox"] = LifecycleNode(
        package="slam_toolbox",
        executable="async_slam_toolbox_node",
        name="slam_toolbox",
        parameters=[
            slam_params.file,
            {
                "use_lifecycle_manager": True,
            },
        ],
        namespace=namespace_vehicle,
        remappings=[("/map", f"/{namespace_vehicle}/map")],
    )

    all_lifecycle_nodes["map_server"] = LifecycleNode(
        package="nav2_map_server",
        executable="map_server",
        name="map_server",
        parameters=[
            {
                "yaml_filename": get_file_path(
                    "alliander_nav2", ["config", "maps"], f"{nav2.map}.yaml"
                ),
                "topic_name": f"/{namespace_vehicle}/map",
            }
        ],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["keepout_costmap_filter_info_server"] = LifecycleNode(
        package="nav2_map_server",
        executable="costmap_filter_info_server",
        name="keepout_costmap_filter_info_server",
        parameters=[keepout_filter_info_server_params.file],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["amcl"] = LifecycleNode(
        package="nav2_amcl",
        executable="amcl",
        name="amcl",
        parameters=[amcl_params.file],
        namespace=namespace_vehicle,
        remappings=[(f"/{namespace_vehicle}/initialpose", "/initialpose")],
    )

    all_lifecycle_nodes["controller_server"] = LifecycleNode(
        package="nav2_controller",
        executable="controller_server",
        name="controller_server",
        parameters=[
            local_costmap_params.file,
            controller_server_params.file,
            follow_path_params.file,
        ],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["planner_server"] = LifecycleNode(
        package="nav2_planner",
        executable="planner_server",
        name="planner_server",
        parameters=[
            global_costmap_params.file,
            planner_server_params.file,
        ],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["behavior_server"] = LifecycleNode(
        package="nav2_behaviors",
        executable="behavior_server",
        name="behavior_server",
        parameters=[behavior_server_params.file],
        namespace=namespace_vehicle,
    )

    all_lifecycle_nodes["bt_navigator"] = LifecycleNode(
        package="nav2_bt_navigator",
        executable="bt_navigator",
        name="bt_navigator",
        parameters=[bt_navigator_params.file],
        namespace=namespace_vehicle,
    )

    remappings = []
    if nav2.gps:
        remappings.extend(
            [
                ("/gps/fix", f"/{namespace_gps}/gps/fix"),
                ("/fromLL", f"/{namespace_vehicle}/fromLL"),
                ("odometry/filtered", f"/{namespace_vehicle}/odometry/global"),
                ("/gps_waypoints", f"/{namespace_vehicle}/gps_waypoints"),
            ]
        )

    all_lifecycle_nodes["waypoint_follower"] = LifecycleNode(
        package="nav2_waypoint_follower",
        executable="waypoint_follower",
        name="waypoint_follower",
        namespace=namespace_vehicle,
        remappings=remappings,
    )

    lifecycle_manager = Node(
        package="nav2_lifecycle_manager",
        executable="lifecycle_manager",
        name="lifecycle_manager_navigation",
        parameters=[{"autostart": True}, {"node_names": lifecycle_nodes_names}],
        namespace=namespace_vehicle,
    )

    keepout_zones_manager = Node(
        package="alliander_nav2",
        executable="keepout_zone_manager",
        namespace=namespace_vehicle,
        remappings=[
            ("/keepout_filter_mask", f"/{namespace_vehicle}/keepout_filter_mask"),
        ],
    )

    # robot-localization nodes
    ekf_global = Node(
        package="robot_localization",
        executable="ekf_node",
        name="ekf_global",
        namespace=namespace_vehicle,
        parameters=[ekf_global_params.file],
        remappings=[
            ("odometry/filtered", f"/{namespace_vehicle}/odometry/global"),
        ],
    )

    navsat_transform = Node(
        package="robot_localization",
        executable="navsat_transform_node",
        name="navsat_transform",
        namespace=namespace_vehicle,
        arguments=["--ros-args", "--log-level", "warn"],
        parameters=[navsat_transform_params.file],
        remappings=[
            ("odometry/filtered", "odometry/global"),
            ("imu", f"/{namespace_imu}/imu/data"),
            ("gps/fix", f"/{namespace_gps}/gps/fix"),
        ],
    )
    odom_gate = Node(
        package="alliander_nav2",
        executable="initialize_odometry_node",
        name="odom_gate",
        namespace=namespace_vehicle,
        remappings=[
            ("gps/fix", f"/{namespace_gps}/gps/fix"),
        ],
    )

    path_to_geopath = Node(
        package="alliander_nav2",
        executable="path_to_geopath_node",
        namespace=namespace_vehicle,
        remappings=[
            ("/plan", f"/{namespace_vehicle}/plan"),
            ("/plan_gps", f"/{namespace_vehicle}/plan_gps"),
        ],
    )

    docking_manager = Node(
        package="alliander_nav2",
        executable="docking_manager",
        namespace=namespace_vehicle,
    )

    nav2_manager = Node(
        package="alliander_nav2",
        executable="nav2_manager.py",
        namespace=namespace_vehicle,
        parameters=[
            {
                "costmap_size": float(nav2.window_size),
                "docking_staging_offset": nav2.docking_staging_offset,
            }
        ],
        remappings=remappings,
    )

    pub_topic = (
        f"/{namespace_vehicle}/cmd_vel_nav"
        if not nav2.collision_monitor
        else f"/{namespace_vehicle}/cmd_vel_raw"
    )

    register_lifecycle_nodes = []
    for node_name in lifecycle_nodes_names:
        register_lifecycle_nodes.append(all_lifecycle_nodes[node_name])

    return [
        SetParameter(name="use_sim_time", value=vehicle_config.simulation),
        SetRemap(src=f"/{namespace_vehicle}/cmd_vel", dst=pub_topic),
        *[Register.on_start(node, context) for node in register_lifecycle_nodes],
        Register.on_start(ekf_global, context) if nav2.gps else SKIP,
        Register.on_start(navsat_transform, context) if nav2.gps else SKIP,
        Register.on_start(odom_gate, context) if nav2.gps else SKIP,
        Register.on_log(lifecycle_manager, "Managed nodes are active", context),
        Register.on_start(path_to_geopath, context) if nav2.gps else SKIP,
        Register.on_log(
            keepout_zones_manager, "Keepout Zone Manager initialized.", context
        )
        if nav2.gps
        else SKIP,
        Register.on_start(docking_manager, context) if nav2.docking else SKIP,
        Register.on_log(nav2_manager, "Controller is ready.", context)
        if nav2.manager
        else SKIP,
    ]


def generate_launch_description() -> LaunchDescription:
    """Generate the launch description for the navigation stack.

    Returns:
        LaunchDescription: The launch description containing the actions to be executed.
    """
    return LaunchDescription(
        [
            platform_arg.declaration,
            OpaqueFunction(function=launch_setup),
        ]
    )
