cmake_minimum_required(VERSION 3.28.0)
set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
list(APPEND EXTRA_ZEPHYR_MODULES "${REPO_ROOT}/modules/unity_cmock")
# Build the application with its own Kconfig options and devicetree overlay.
set(KCONFIG_ROOT "${REPO_ROOT}/applications/sensor_node/Kconfig")
set(DTC_OVERLAY_FILE "${REPO_ROOT}/applications/sensor_node/app.overlay")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensor_node_unit_test)

unity_test(src/main.c)
cmock_mock(${REPO_ROOT}/modules/imu/include/imu.h)
cmock_mock(src/i2c_bus.h)

target_include_directories(app PRIVATE ${REPO_ROOT}/applications/sensor_node/include)
target_sources(app PRIVATE
  ${REPO_ROOT}/applications/sensor_node/src/application.c  # Code under test
  src/devices.c
)
