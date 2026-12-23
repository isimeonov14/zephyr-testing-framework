#!/usr/bin/env bash
# The radio link is cut from 5.5 s to 11.5 s. The sensor node keeps reading, and the
# receiver reconnects and reports the lost samples.
source "$(dirname "$0")/_common.sh"

# Signal loss over time: <microseconds> <dB>
printf '%s\n' '0 40' '5500000 40' '5500001 200' '11500000 200' '11500001 40' >"${logs}/loss.txt"
# The same loss in both directions: <from device> <to device> : <file>
printf '%s\n' "0 1 : \"${logs}/loss.txt\"" "1 0 : \"${logs}/loss.txt\"" >"${logs}/channel.txt"

start_device sensor_node 0
start_device receiver 1
# Only the BLE_simple modem takes the signal strength into account.
run_radio 2 20.5e6 -defmodem=BLE_simple -channel=multiatt \
    -argschannel -at=40 -file="${logs}/channel.txt"

expect_samples_read 20
{
    samples 0 4
    echo "IMU_LOST count=7"
    samples 12 19
} | expect_received
