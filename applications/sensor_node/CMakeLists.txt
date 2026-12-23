cmake_minimum_required(VERSION 3.28.0)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
list(APPEND BOARD_ROOT "${REPO_ROOT}")
list(APPEND EXTRA_ZEPHYR_MODULES
  "${REPO_ROOT}/modules/ble_stream"
  "${REPO_ROOT}/modules/fake_imu"  # Used only by boards/nrf52_bsim.overlay
  "${REPO_ROOT}/modules/imu"
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensor_node)

target_include_directories(app PRIVATE include)
target_sources(app PRIVATE
  src/main.c
  src/application.c
)
