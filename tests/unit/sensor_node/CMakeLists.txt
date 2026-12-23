cmake_minimum_required(VERSION 3.28.0)
set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(SENSOR_NODE "${REPO_ROOT}/applications/sensor_node")
list(APPEND EXTRA_ZEPHYR_MODULES
  "${REPO_ROOT}/modules/unity_cmock"
  "${REPO_ROOT}/modules/imu"  # Only for the real imu_packet.c
)
# Build the application with its own Kconfig options and devicetree overlay.
set(KCONFIG_ROOT "${SENSOR_NODE}/Kconfig")
set(DTC_OVERLAY_FILE "${SENSOR_NODE}/app.overlay")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensor_node_unit_test)

unity_test(src/main.c)
cmock_mock(${REPO_ROOT}/modules/imu/include/imu.h)
cmock_mock(${REPO_ROOT}/modules/ble_stream/include/ble_stream.h)

target_include_directories(app PRIVATE ${SENSOR_NODE}/include)
target_sources(app PRIVATE
  ${SENSOR_NODE}/src/application.c  # Code under test
  src/devices.c
)
