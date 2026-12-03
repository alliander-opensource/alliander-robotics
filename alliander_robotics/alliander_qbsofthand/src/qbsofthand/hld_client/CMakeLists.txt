# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(hld_client VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wconversion)
endif ()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(hld_interfaces REQUIRED)

if (BUILD_TESTING)
    find_package(ament_lint_auto REQUIRED)
    set(ament_cmake_copyright_FOUND TRUE)
    set(ament_cmake_cpplint_FOUND TRUE)
    ament_lint_auto_find_test_dependencies()
endif ()

add_executable(hld_client
        src/main.cpp
        src/HLDClient.cpp
)

target_include_directories(hld_client PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

ament_target_dependencies(hld_client rclcpp hld_interfaces)

install(TARGETS
        hld_client
        DESTINATION lib/${PROJECT_NAME}
)

ament_package()
