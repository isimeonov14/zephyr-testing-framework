# shellcheck shell=bash
# Helpers: run the applications in BabbleSim and check what they print.
source "${ZEPHYR_BASE}/tests/bsim/sh_common.source"

simulation_id="${BOARD_TS}_streaming_$(basename "$0" .sh)"
logs="$(mktemp -d)"
trap 'tail -n +1 "${logs}"/*.log; rm -r "${logs}"' EXIT
cd "${BSIM_OUT_PATH}/bin" || exit 1

# start_device <application> <device number>
start_device() {
    Execute "./bs_${BOARD_TS}_$1" -s="${simulation_id}" -d="$2" >"${logs}/$1.log" 2>&1
}

# run_radio <number of devices> <simulated microseconds> [radio options]
run_radio() {
    Execute ./bs_2G4_phy_v1 -s="${simulation_id}" -D="$1" -sim_length="$2" "${@:3}" \
        >"${logs}/radio.log" 2>&1
    wait_for_background_jobs
}

# expect_samples_read <count>: the sensor node takes one sample per second.
expect_samples_read() {
    local count
    count="$(grep -c IMU_SAMPLE_OK "${logs}/sensor_node.log")"
    if [ "${count}" -ne "$1" ]; then
        echo "FAIL: the sensor node read ${count} samples instead of $1"
        exit 1
    fi
}

# expect_received: compare the receiver's output with the expected lines on stdin.
expect_received() {
    if ! diff - <(grep -oE 'IMU_(RECEIVED|LOST).*' "${logs}/receiver.log"); then
        echo "FAIL: unexpected samples (< expected, > received)"
        exit 1
    fi
}

# samples <first> <last>: the receiver's output for these samples of the fake IMU.
samples() {
    local seq n
    for seq in $(seq "$1" "$2"); do
        n=$((seq + 1))
        printf 'IMU_RECEIVED seq=%d accel=%d,%d,%d gyro=%d,%d,%d\n' "${seq}" \
            $((n * 1000000)) $(((n + 1) * 1000000)) $(((n + 2) * 1000000)) \
            $((-n * 1000000)) $((-(n + 1) * 1000000)) $((-(n + 2) * 1000000))
    done
}
