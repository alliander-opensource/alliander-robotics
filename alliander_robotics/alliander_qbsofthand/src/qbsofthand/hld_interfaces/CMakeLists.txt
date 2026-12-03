# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(hld_interfaces)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif ()

#find dependencies
find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
        "srv/InitQBSoftHand.srv"
        "srv/SetClosure.srv"
        "srv/SetQueue.srv"
        "srv/IsInitialized.srv"
        "srv/IsHolding.srv"
        "srv/GetPosition.srv"
        "srv/GetCurrent.srv"
        "srv/GetVelocity.srv"
        "srv/EmergencyStop.srv"
)

ament_export_dependencies(rosidl_default_runtime)

install(
        FILES include/hld_interfaces.hpp
        DESTINATION include/${PROJECT_NAME}/${PROJECT_NAME}
)
ament_export_include_directories(include/${PROJECT_NAME})

ament_package()