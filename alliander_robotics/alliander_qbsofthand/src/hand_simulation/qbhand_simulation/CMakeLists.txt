# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(qbhand_simulation)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif ()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(qbhand_interfaces REQUIRED)
find_package(urdf REQUIRED)

add_executable(qbhand_joint_state_simulator
        src/main.cpp
        src/joint_state_simulator.cpp
)
target_compile_features(qbhand_joint_state_simulator PUBLIC cxx_std_17)
target_include_directories(qbhand_joint_state_simulator PRIVATE include)
ament_target_dependencies(qbhand_joint_state_simulator
        rclcpp
        sensor_msgs
        std_msgs
        std_srvs
        qbhand_interfaces
        urdf
)

install(TARGETS qbhand_joint_state_simulator
        DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch
        DESTINATION share/${PROJECT_NAME}
)

if (BUILD_TESTING)
    find_package(ament_cmake_gtest REQUIRED)
    find_package(Threads REQUIRED)

    ament_add_gtest(test_joint_state_simulator
            test/test_joint_state_simulator.cpp
            src/joint_state_simulator.cpp
    )
    target_compile_features(test_joint_state_simulator PUBLIC cxx_std_17)
    target_include_directories(test_joint_state_simulator PRIVATE include)
    ament_target_dependencies(test_joint_state_simulator
            rclcpp
            sensor_msgs
            std_msgs
            std_srvs
            qbhand_interfaces
            urdf
    )
    target_link_libraries(test_joint_state_simulator Threads::Threads)
endif ()

ament_package()
