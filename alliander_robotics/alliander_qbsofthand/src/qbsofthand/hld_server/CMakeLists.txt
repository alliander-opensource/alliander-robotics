# SPDX-FileCopyrightText: Alliander N. V.

# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(hld_server VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wconversion)
endif ()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(hld_interfaces REQUIRED)
find_package(qbhand_interfaces REQUIRED)
find_package(Boost REQUIRED)

set(LLD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../lld)
set(HLD_CLIENT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../hld_client)
set(TEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../test)

# qbrobotics API: wordt NIET meegeleverd in de repo, maar tijdens de Docker-build
# opgehaald en gebouwd. Het pad naar de gebouwde libs komt uit QBDEVICE_API_DIR
# (CMake-variabele of environment variable).
if (NOT DEFINED QBDEVICE_API_DIR)
    set(QBDEVICE_API_DIR "$ENV{QBDEVICE_API_DIR}")
endif ()

find_library(QB_SERIAL_LIB NAMES Serial libSerial
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES lib NO_DEFAULT_PATH)
find_library(QB_DRIVER_LIB NAMES qbrobotics_driver_IN
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES lib NO_DEFAULT_PATH)

if (NOT QB_SERIAL_LIB OR NOT QB_DRIVER_LIB)
    message(FATAL_ERROR
            "qbrobotics libs niet gevonden in '${QBDEVICE_API_DIR}'. "
            "Zet QBDEVICE_API_DIR naar de map met de gebouwde qbdevice-api libs.")
endif ()

# Header van de industry-API (ook uit qbshin-ros)
find_path(QB_API_INCLUDE_DIR qbsofthand_industry_api.h
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES include NO_DEFAULT_PATH)
if (NOT QB_API_INCLUDE_DIR)
    message(FATAL_ERROR "qbsofthand_industry_api.h niet gevonden in '${QBDEVICE_API_DIR}/include'.")
endif ()
include_directories(${QB_API_INCLUDE_DIR})

if (NOT DEFINED QBDEVICE_API_DIR)
    set(QBDEVICE_API_DIR "$ENV{QBDEVICE_API_DIR}")
endif ()

find_library(QB_SERIAL_LIB NAMES Serial libSerial
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES lib NO_DEFAULT_PATH)
find_library(QB_DRIVER_LIB NAMES qbrobotics_driver_IN
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES lib NO_DEFAULT_PATH)

if (NOT QB_SERIAL_LIB OR NOT QB_DRIVER_LIB)
    message(FATAL_ERROR
            "qbrobotics libs not found in '${QBDEVICE_API_DIR}'. "
            "Set QBDEVICE_API_DIR to the folder with the build qbdevice-api libs.")
endif ()

# Header van de industry-API (ook uit qbshin-ros)
find_path(QB_API_INCLUDE_DIR qbsofthand_industry_api.h
        HINTS ${QBDEVICE_API_DIR} PATH_SUFFIXES include NO_DEFAULT_PATH)
if (NOT QB_API_INCLUDE_DIR)
    message(FATAL_ERROR "qbsofthand_industry_api.h not found in '${QBDEVICE_API_DIR}/include'.")
endif ()
include_directories(${QB_API_INCLUDE_DIR})

add_library(qb_serial STATIC IMPORTED)
add_library(qb_driver STATIC IMPORTED)
set_target_properties(qb_serial PROPERTIES IMPORTED_LOCATION ${QB_SERIAL_LIB})
set_target_properties(qb_driver PROPERTIES IMPORTED_LOCATION ${QB_DRIVER_LIB})
set_target_properties(qb_driver PROPERTIES INTERFACE_LINK_LIBRARIES qb_serial)

# LLD lib ethernet
add_library(lld_ethernet ${LLD_DIR}/LLDQBSoftHand.cpp)

# LLD lib serial
add_library(lld_serial
        ${LLD_DIR}/LLDQBSoftHandSerial.cpp
        ${LLD_DIR}/Serial.cpp
)

# LLD lib simulation
add_library(lld_simulation
        ${LLD_DIR}/LLDQBSoftHandSimulation.cpp)

ament_target_dependencies(lld_serial rclcpp)
target_include_directories(lld_serial SYSTEM PUBLIC ${Boost_INCLUDE_DIRS})
ament_target_dependencies(lld_ethernet rclcpp)
ament_target_dependencies(lld_simulation rclcpp qbhand_interfaces)

foreach (lib lld_ethernet lld_serial lld_simulation)
    target_include_directories(${lib} PUBLIC ../include)
endforeach ()

find_program(CLANG_FORMAT clang-format)

if (CLANG_FORMAT)
    if (NOT DEFINED CLANG_FORMAT_STYLE)
        set(CLANG_FORMAT_STYLE file)
    endif ()

    file(GLOB_RECURSE ALL_SOURCE_FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
            ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}../test/*.cpp
    )

    add_custom_target(clang-format
            COMMAND ${CLANG_FORMAT} -i --style=${CLANG_FORMAT_STYLE} ${ALL_SOURCE_FILES}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
else ()
    message(WARNING "clang-format not found in PATH")
endif ()

add_library(hld_server_core
        src/HLDServer.cpp
        ${HLD_CLIENT_DIR}/src/HLDClient.cpp)

target_include_directories(hld_server_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${HLD_CLIENT_DIR}/include
        ../include)

ament_target_dependencies(hld_server_core rclcpp hld_interfaces qbhand_interfaces)
target_link_libraries(hld_server_core lld_serial lld_ethernet lld_simulation)

add_executable(hld_server src/main.cpp)
target_link_libraries(hld_server hld_server_core qb_driver)

install(TARGETS hld_server RUNTIME DESTINATION lib/${PROJECT_NAME})

if (BUILD_TESTING)
    find_package(ament_cmake_gtest REQUIRED)

    ament_add_gtest(test_lld_qb_soft_hand
            ${TEST_DIR}/LLDQBSoftHandTest.cpp
    )
    target_link_libraries(test_lld_qb_soft_hand lld_serial pthread util)
    ament_target_dependencies(test_lld_qb_soft_hand hld_interfaces)

    ament_add_gtest(test_lld_qb_soft_hand_simulation
            ${TEST_DIR}/LLDQBSoftHandSimulationTest.cpp
    )
    target_link_libraries(test_lld_qb_soft_hand_simulation lld_ethernet lld_simulation pthread util)
    ament_target_dependencies(test_lld_qb_soft_hand_simulation hld_interfaces)

    ament_add_gtest(hld_test ${TEST_DIR}/HLDQBSoftHandTest.cpp TIMEOUT 60)
    target_link_libraries(hld_test hld_server_core qb_driver)
    ament_target_dependencies(hld_test hld_interfaces)

endif ()

ament_package()