# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.5)
project(alliander_nav2)

# CMake dependencies:
find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(alliander_interfaces REQUIRED)
find_package(geographic_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(geographic_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(nav2_msgs REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS core imgproc)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(robot_localization REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GEOGRAPHICLIB REQUIRED IMPORTED_TARGET geographiclib)

# Python package:
ament_python_install_package(${PROJECT_NAME})

# Python executables:
install(
  DIRECTORY src_py/
  DESTINATION lib/${PROJECT_NAME}
)

# Shared folders:
install(
  DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
)

# docking_manager_node
add_executable(docking_manager src/docking_manager.cpp)
ament_target_dependencies(docking_manager
  rclcpp
  rclcpp_action
  tf2_ros
  tf2_geometry_msgs
  nav2_msgs
  alliander_interfaces
)
install(TARGETS docking_manager DESTINATION lib/${PROJECT_NAME})

# keepout_zone_manager_node
include_directories(include)
add_executable(keepout_zone_manager src/keepout_zone_manager.cpp)
target_include_directories(keepout_zone_manager PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${OpenCV_INCLUDE_DIRS})
ament_target_dependencies(keepout_zone_manager
  rclcpp
  geographic_msgs
  nav_msgs
  sensor_msgs
  std_srvs
  tf2_ros
  alliander_interfaces
)
target_link_libraries(keepout_zone_manager PkgConfig::GEOGRAPHICLIB ${OpenCV_LIBS})
install(TARGETS keepout_zone_manager DESTINATION lib/${PROJECT_NAME}
)

# initialize_odometry_node
add_executable(initialize_odometry_node src/initialize_global_odometry.cpp)
ament_target_dependencies(initialize_odometry_node
  rclcpp
  robot_localization
  alliander_interfaces
  sensor_msgs
  std_srvs
)
target_link_libraries(initialize_odometry_node PkgConfig::GEOGRAPHICLIB)
install(TARGETS initialize_odometry_node DESTINATION lib/${PROJECT_NAME})

# path_to_geopath_node
add_executable(path_to_geopath_node src/path_to_geopath.cpp)
ament_target_dependencies(path_to_geopath_node
  rclcpp
  alliander_interfaces
  geographic_msgs
  geometry_msgs
  nav_msgs
  tf2_ros
  tf2_geometry_msgs
)
target_link_libraries(path_to_geopath_node PkgConfig::GEOGRAPHICLIB)
install(TARGETS path_to_geopath_node DESTINATION lib/${PROJECT_NAME})

# alliander_nav2_bt_nodes
add_library(alliander_nav2_bt_nodes SHARED src/alliander_nav2_bt_nodes.cpp)
target_include_directories(alliander_nav2_bt_nodes PRIVATE include)
ament_target_dependencies(alliander_nav2_bt_nodes
  behaviortree_cpp
  rclcpp
  geometry_msgs
  diagnostic_msgs
)
target_compile_definitions(alliander_nav2_bt_nodes PRIVATE BT_PLUGIN_EXPORT)
install(TARGETS alliander_nav2_bt_nodes LIBRARY DESTINATION lib)

ament_package()
