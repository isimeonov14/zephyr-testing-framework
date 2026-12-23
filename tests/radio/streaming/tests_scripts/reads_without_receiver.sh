#!/usr/bin/env bash
# The sensor node reads the IMU although no receiver exists.
source "$(dirname "$0")/_common.sh"

start_device sensor_node 0
run_radio 1 10.5e6

expect_samples_read 10
