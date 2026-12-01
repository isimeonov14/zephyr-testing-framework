cmake_minimum_required(VERSION 3.28.0)
set(KCONFIG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../Kconfig")
list(APPEND DTS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(cmock_application_tests)

# Nordic's helpers prepare real Zephyr headers, including inline/syscall APIs.
cmock_handle(${ZEPHYR_BASE}/include/zephyr/device.h zephyr
  FUNC_EXCLUDE ".*DEVICE_DT_NAME_GET" ".*device_get_dt_nodelabels"
  WORD_EXCLUDE ".*device_visitor_callback_t.*")
# CMock parses text rather than preprocessing CONFIG_I2C_STATS blocks. These
# declarations are statistics macros, not functions to mock. init_fn is a
# parameter inside Z_I2C_INIT_FN, not a linkable function either.
cmock_handle(${ZEPHYR_BASE}/include/zephyr/drivers/i2c.h zephyr/drivers
  FUNC_EXCLUDE "STATS_[A-Z0-9_]+" "init_fn"
  WORD_EXCLUDE "STATS_SECT_END")
cmock_handle(${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/imu/include/imu.h)

test_runner_generate(src/main.c)
target_include_directories(app PRIVATE ../../../include)
# main.c includes application.c to exercise its private helpers as well as app_run().
# Do not compile application.c a second time or link the real IMU implementation.
target_sources(app PRIVATE src/main.c src/devices.c)
