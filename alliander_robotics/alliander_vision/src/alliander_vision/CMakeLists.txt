# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.5)
project(alliander_vision)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wconversion)

find_package(ament_cmake REQUIRED)
find_package(OpenCV REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(alliander_interfaces REQUIRED)

add_executable(object_detection
        src/main.cpp
        src/Detector.cpp
        src/ObjectDetectionFactory.cpp
        src/HumanDetection.cpp
        src/ScrewdriverDetection.cpp
        src/CandidateFinder.cpp
        src/DebugWindows/DebugWindows.cpp
        src/Preprocessor.cpp
        src/ProfileAnalyzer.cpp
        src/LLDCamera/RosCamera.cpp
        src/ScrewdriverClassifier.cpp
        src/ScrewdriverDetector.cpp
)

target_include_directories(object_detection PRIVATE
        ${OpenCV_INCLUDE_DIRS}
        include
        src/DebugWindows
)

target_link_libraries(object_detection ${OpenCV_LIBS})

ament_target_dependencies(object_detection
        cv_bridge
        rclcpp
        geometry_msgs
        sensor_msgs
        tf2
        tf2_ros
        tf2_geometry_msgs
        alliander_interfaces
)

install(TARGETS object_detection DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
    find_package(ament_cmake_gtest REQUIRED)

    ament_add_gtest(screwdriver_classifier_test
            tests/ScrewdriverClassifierTest.cpp
            src/ScrewdriverClassifier.cpp
    )
    target_include_directories(screwdriver_classifier_test PRIVATE
            ${OpenCV_INCLUDE_DIRS}
            include
    )
    target_link_libraries(screwdriver_classifier_test ${OpenCV_LIBS})

    ament_add_gtest(vision_detection_test
            tests/VisionDetectionTest.cpp
            src/ObjectDetectionFactory.cpp
            src/HumanDetection.cpp
            src/ScrewdriverDetection.cpp
            src/ScrewdriverDetector.cpp
            src/Preprocessor.cpp
            src/CandidateFinder.cpp
            src/ProfileAnalyzer.cpp
            src/ScrewdriverClassifier.cpp
    )
    target_include_directories(vision_detection_test PRIVATE
            ${OpenCV_INCLUDE_DIRS}
            include
    )
    target_link_libraries(vision_detection_test ${OpenCV_LIBS})
endif()

ament_package()
