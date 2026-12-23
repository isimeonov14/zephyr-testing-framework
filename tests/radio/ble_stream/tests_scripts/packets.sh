#!/usr/bin/env bash
# Run both devices in one simulation. Each device checks itself; its exit code is the result.
source "${ZEPHYR_BASE}/tests/bsim/sh_common.source"

simulation_id="${BOARD_TS}_ble_stream_packets"
cd "${BSIM_OUT_PATH}/bin" || exit 1

Execute "./bs_${BOARD_TS}_ble_stream_sender" -s="${simulation_id}" -d=0 -testid=ble_stream
Execute "./bs_${BOARD_TS}_ble_stream_receiver" -s="${simulation_id}" -d=1 -testid=ble_stream
# The radio: number of devices and simulated time in microseconds
Execute ./bs_2G4_phy_v1 -s="${simulation_id}" -D=2 -sim_length=5e6

wait_for_background_jobs
