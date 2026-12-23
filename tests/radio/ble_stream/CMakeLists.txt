cmake_minimum_required(VERSION 3.28.0)
set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
list(APPEND EXTRA_ZEPHYR_MODULES "${REPO_ROOT}/modules/ble_stream")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ble_stream_radio_test)

target_sources(app PRIVATE src/main.c)
target_sources_ifdef(CONFIG_BLE_STREAM_SENDER app PRIVATE src/sender.c)
target_sources_ifdef(CONFIG_BLE_STREAM_RECEIVER app PRIVATE src/receiver.c)

# Zephyr's and BabbleSim's test macros
target_include_directories(app PRIVATE
  ${ZEPHYR_BASE}/tests/bsim/babblekit/include
  $ENV{BSIM_COMPONENTS_PATH}/libUtilv1/src
  $ENV{BSIM_COMPONENTS_PATH}/libPhyComv1/src
)
