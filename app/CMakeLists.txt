cmake_minimum_required(VERSION 3.20.0)

list(APPEND BOARD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
list(APPEND EXTRA_ZEPHYR_MODULES "${CMAKE_CURRENT_SOURCE_DIR}/modules/imu")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(imu_application)

target_include_directories(app PRIVATE src)
target_sources(app PRIVATE
  src/main.c
  src/application.c
  src/board.c
  src/telemetry.c
)
