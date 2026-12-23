#!/usr/bin/env bash
# Every sample arrives, in order and unchanged.
source "$(dirname "$0")/_common.sh"

start_device sensor_node 0
start_device receiver 1
run_radio 2 10.5e6

expect_samples_read 10
samples 0 9 | expect_received
