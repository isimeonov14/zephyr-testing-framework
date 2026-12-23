cmake_minimum_required(VERSION 3.28.0)
set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../..")
list(APPEND EXTRA_ZEPHYR_MODULES
  "${REPO_ROOT}/modules/unity_cmock"
  "${REPO_ROOT}/app/modules/imu"
)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(imu_format_unit_test)

unity_test(src/main.c)
