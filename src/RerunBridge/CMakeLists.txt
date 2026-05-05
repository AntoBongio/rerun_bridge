cmake_minimum_required(VERSION 3.22)
project(rerun_bridge)

# ── C++ standard ──────────────────────────────────────────────────────────────
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

#add_compile_options(-Wall -Wextra -Wpedantic -Werror -Wconversion -Wdouble-promotion -Wfloat-equal -Wshadow -frecord-gcc-switches)

# ── ROS 2 dependencies ────────────────────────────────────────────────────────
find_package(ament_cmake      REQUIRED)
find_package(rclcpp            REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(uls_eps_msgs      REQUIRED)
find_package(builtin_interfaces REQUIRED)

# ── Rerun C++ SDK ─────────────────────────────────────────────────────────────
# CMAKE_POSITION_INDEPENDENT_CODE must be set BEFORE FetchContent_MakeAvailable
# so that librerun_sdk.a is compiled with -fPIC and can be linked into our .so
include(FetchContent)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
FetchContent_Declare(rerun_sdk URL
    https://github.com/rerun-io/rerun/releases/latest/download/rerun_cpp_sdk.zip)
FetchContent_MakeAvailable(rerun_sdk)


# ── Bridge node library ───────────────────────────────────────────────────────
add_library(RerunBridge_Node SHARED src/RerunBridge.cpp)
target_include_directories(
  RerunBridge_Node
  PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>"
)

target_link_libraries(
  RerunBridge_Node
  rclcpp::rclcpp
  ${uls_eps_msgs_TARGETS}
  rerun_sdk
)

add_library(RerunBridge SHARED src/Component.cpp)
target_include_directories(
  RerunBridge
  PRIVATE
  include
)
target_link_libraries(
  RerunBridge
  RerunBridge_Node
  rclcpp_components::component
)

rclcpp_components_register_node(
  RerunBridge
  PLUGIN "rerun_bridge::RerunBridge"
  EXECUTABLE RerunBridgeExecutable
)

# ──────────────────────────────────────────────────────────────────────────────
# Install
# ──────────────────────────────────────────────────────────────────────────────
install(TARGETS RerunBridge_Node RerunBridge
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
  INCLUDES DESTINATION include)

install(DIRECTORY include/ DESTINATION include)

install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

install(DIRECTORY params DESTINATION share/${PROJECT_NAME})

# ──────────────────────────────────────────────────────────────────────────────
# Export
# ──────────────────────────────────────────────────────────────────────────────
ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)

ament_export_dependencies(
  rclcpp
  rclcpp_components
  uls_eps_msgs
)

# ──────────────────────────────────────────────────────────────────────────────
# Testing
# ──────────────────────────────────────────────────────────────────────────────
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()