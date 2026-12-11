cmake_minimum_required(VERSION 3.8)
project(daheng_camera)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(OpenCV REQUIRED)

# ---- 大恒 Galaxy SDK ----------------------------------------------------
# 头文件在 GxIAPI.h 所在的目录，动态库是 libgxiapi.so
find_path(GXIAPI_INCLUDE_DIR
  NAMES GxIAPI.h
  PATHS
    /home/xvch/sdk/galaxy/inc
    /opt/Galaxy/inc
    /usr/local/include
    /usr/include
    ${CMAKE_SOURCE_DIR}/sdk/include
)

find_library(GXIAPI_LIBRARY
  NAMES gxiapi
  PATHS
    /home/xvch/sdk/galaxy/lib/x86_64
    /home/xvch/sdk/galaxy/lib
    /usr/lib
    /opt/Galaxy/lib
    /usr/local/lib
    ${CMAKE_SOURCE_DIR}/sdk/lib
)

if(NOT GXIAPI_INCLUDE_DIR OR NOT GXIAPI_LIBRARY)
  message(FATAL_ERROR
    "\n"
    "========== 找不到大恒 Galaxy SDK ==========\n"
    "  GxIAPI.h      : ${GXIAPI_INCLUDE_DIR}\n"
    "  libgxiapi.so  : ${GXIAPI_LIBRARY}\n"
    "\n"
    "  请先安装 Linux 版 Galaxy SDK（大恒官网 -> 下载中心 -> Galaxy SDK）。\n"
    "  装完后用下面两条命令确认真实路径：\n"
    "    find /opt /usr -name GxIAPI.h 2>/dev/null\n"
    "    find /opt /usr -name 'libgxiapi*' 2>/dev/null\n"
    "  再把路径填到本文件上方 PATHS 列表里。\n"
    "===========================================\n")
endif()

message(STATUS "大恒 SDK 头文件: ${GXIAPI_INCLUDE_DIR}")
message(STATUS "大恒 SDK 库    : ${GXIAPI_LIBRARY}")

# ---- 可执行文件 --------------------------------------------------------
add_executable(camera_node src/camera.cpp)

target_include_directories(camera_node PRIVATE
  ${GXIAPI_INCLUDE_DIR}
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(camera_node ${GXIAPI_LIBRARY} ${OpenCV_LIBS})

ament_target_dependencies(camera_node
  rclcpp
  sensor_msgs
)

# config/ 和 launch/ 装到 install/daheng_camera/share/daheng_camera 下
install(DIRECTORY
  config
  launch
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(TARGETS
  camera_node
  DESTINATION lib/${PROJECT_NAME}
)

# SDK 的 .so 在运行时也要找得到：装完之后需要
#   export LD_LIBRARY_PATH=<SDK的lib目录>:$LD_LIBRARY_PATH
# 或者把 SDK 的 lib 目录写进 /etc/ld.so.conf.d/ 再 sudo ldconfig

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
