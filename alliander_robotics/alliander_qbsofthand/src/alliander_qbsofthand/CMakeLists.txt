# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.8)
project(alliander_qbsofthand)

find_package(ament_cmake REQUIRED)

install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
install(PROGRAMS scripts/initialize_hand.py DESTINATION lib/${PROJECT_NAME})

ament_package()
