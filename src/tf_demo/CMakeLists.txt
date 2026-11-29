cmake_minimum_required(VERSION 3.8)
project(tf_demo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(turtlesim REQUIRED)

# 静态广播器
add_executable(static_tf_broadcaster src/static_tf_broadcaster.cpp)
target_compile_features(static_tf_broadcaster PUBLIC cxx_std_17)
ament_target_dependencies(
  static_tf_broadcaster
  rclcpp
  tf2
  tf2_ros
  geometry_msgs
)

# 监听器
add_executable(tf_listener src/tf_listener.cpp)
target_compile_features(tf_listener PUBLIC cxx_std_17)
ament_target_dependencies(
  tf_listener
  rclcpp
  tf2
  tf2_ros
  geometry_msgs
)

# 小乌龟动态广播 
add_executable(turtle_tf_broadcaster src/turtle_tf_broadcaster.cpp)
target_compile_features(turtle_tf_broadcaster PUBLIC cxx_std_17)
ament_target_dependencies(
  turtle_tf_broadcaster
  rclcpp
  tf2
  tf2_ros
  geometry_msgs
  turtlesim
)

install(TARGETS
  static_tf_broadcaster
  tf_listener
  turtle_tf_broadcaster
  DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()