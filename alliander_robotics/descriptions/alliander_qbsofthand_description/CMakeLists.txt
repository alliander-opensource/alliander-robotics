# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(qbhand_description)

find_package(ament_cmake REQUIRED)
find_package(xacro REQUIRED)

# Xacro resolves $(find qbhand_description) while generating the model.
# Register the source package in a temporary ament index for this build step.
set(XACRO_AMENT_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/xacro_ament")
file(MAKE_DIRECTORY
  "${XACRO_AMENT_PREFIX}/share/ament_index/resource_index/packages"
  "${XACRO_AMENT_PREFIX}/share")
file(WRITE
  "${XACRO_AMENT_PREFIX}/share/ament_index/resource_index/packages/${PROJECT_NAME}"
  "")
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}"
  "${XACRO_AMENT_PREFIX}/share/${PROJECT_NAME}" SYMBOLIC)

set(GENERATED_URDF "${CMAKE_CURRENT_BINARY_DIR}/urdf/qbhand.urdf")
file(GLOB_RECURSE HAND_DESCRIPTION_INPUTS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/urdf/*"
  "${CMAKE_CURRENT_SOURCE_DIR}/config/*")

add_custom_command(
  OUTPUT "${GENERATED_URDF}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/urdf"
  COMMAND "${CMAKE_COMMAND}" -E env
    "AMENT_PREFIX_PATH=${XACRO_AMENT_PREFIX}:$ENV{AMENT_PREFIX_PATH}"
    xacro "${CMAKE_CURRENT_SOURCE_DIR}/urdf/qbhand.urdf.xacro"
      -o "${GENERATED_URDF}"
  DEPENDS ${HAND_DESCRIPTION_INPUTS}
  COMMENT "Expanding qbhand Xacro into URDF"
  VERBATIM)
add_custom_target(${PROJECT_NAME}_urdf ALL DEPENDS "${GENERATED_URDF}")

install(DIRECTORY config meshes rviz urdf
  DESTINATION "share/${PROJECT_NAME}")
install(FILES "${GENERATED_URDF}"
  DESTINATION "share/${PROJECT_NAME}/urdf")

ament_package()
