cmake_minimum_required(VERSION 3.8)
project(teleop_rviz_plugin)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(pluginlib REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)
find_package(rclcpp REQUIRED)
find_package(rviz_common REQUIRED)

set(CMAKE_AUTOMOC ON)
add_definitions(-DQT_NO_KEYWORDS)

# Core library. The headers are listed so that AUTOMOC finds them.
add_library(${PROJECT_NAME}_core SHARED
  include/${PROJECT_NAME}/drive_tab_widget.hpp
  include/${PROJECT_NAME}/joystick_widget.hpp
  include/${PROJECT_NAME}/keyboard_widget.hpp
  include/${PROJECT_NAME}/settings_tab_widget.hpp
  include/${PROJECT_NAME}/teleop_display.hpp
  include/${PROJECT_NAME}/teleop_frame.hpp
  src/drive_tab_widget.cpp
  src/joystick_widget.cpp
  src/keyboard_widget.cpp
  src/settings_tab_widget.cpp
  src/teleop_command.cpp
  src/teleop_display.cpp
  src/teleop_frame.cpp
)
target_compile_features(${PROJECT_NAME}_core PUBLIC cxx_std_17)
target_include_directories(${PROJECT_NAME}_core PUBLIC include)
target_link_libraries(${PROJECT_NAME}_core PUBLIC
  ${geometry_msgs_TARGETS}
  Qt5::Core
  Qt5::Gui
  Qt5::Widgets
  rclcpp::rclcpp
  rviz_common::rviz_common
)

# Plugin library
add_library(${PROJECT_NAME} SHARED src/plugin_init.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_core pluginlib::pluginlib)
pluginlib_export_plugin_description_file(rviz_common teleop_rviz_plugin_description.xml)
install(TARGETS ${PROJECT_NAME}_core ${PROJECT_NAME} DESTINATION lib)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_teleop test/test_teleop.cpp ENV QT_QPA_PLATFORM=offscreen)
  target_link_libraries(test_teleop ${PROJECT_NAME}_core)
endif()

ament_package()
