#!/usr/bin/env bash
# Run the existing application system test, not the nested IMU module suites.
set -euo pipefail
repo_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_dir"
workspace_dir="$(west topdir)"
# Container outputs never reuse the host's Windows CMake cache.
output_dir="$repo_dir/build/container/tests/system"
mkdir -p "$(dirname -- "$output_dir")"
cd "$workspace_dir"
printf 'Running renode.i2c.sensor; reports: %s\n' "$output_dir"
set +e
west twister \
    -T "$repo_dir/app" \
    -s renode.i2c.sensor \
    --board-root "$repo_dir/boards" \
    -p nrf52840dk/nrf52840/renode \
    -O "$output_dir" \
    --inline-logs \
    "$@"
result=$?
set -e
printf '\nTwister exit code: %s\nReports: %s\n' "$result" "$output_dir"
printf 'Summary: %s/twister.json\nRobot: find the per-scenario report.html and log.html\n' \
    "$output_dir"
exit "$result"
