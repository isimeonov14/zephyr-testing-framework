cmake_minimum_required(VERSION 3.28.0)
list(APPEND EXTRA_ZEPHYR_MODULES "${CMAKE_CURRENT_SOURCE_DIR}/../../../modules/imu")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(unity_format_tests)

test_runner_generate(src/main.c)
target_sources(app PRIVATE src/main.c)
