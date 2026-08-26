cmake_minimum_required(VERSION 3.8)
project(can_decoder)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(can_msgs REQUIRED)
find_package(nissan_leaf_msgs REQUIRED)
find_package(std_msgs REQUIRED)

add_executable(vehicle_dynamics_node
  src/vehicle_dynamics_node.cpp
  src/car_can_aze0.c
)
set_source_files_properties(src/car_can_aze0.c PROPERTIES LANGUAGE C)
target_include_directories(vehicle_dynamics_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(vehicle_dynamics_node)
ament_target_dependencies(vehicle_dynamics_node
  rclcpp
  can_msgs
  nissan_leaf_msgs
  std_msgs
)

install(TARGETS vehicle_dynamics_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

# Install python bridge script and launch files
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  # These files are generated from the DBC and retain cantools formatting.
  set(ament_cmake_uncrustify_ADDITIONAL_EXCLUDE
    "src/car_can_aze0.c"
    "src/car_can_aze0.h"
  )
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
