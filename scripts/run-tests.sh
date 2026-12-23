#!/usr/bin/env bash
# Run the tests with Twister inside the project container.
# Usage: scripts/run-tests.sh [all|unit|integration|system|radio|build] [Twister options]
set -euo pipefail
repo_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"

level="${1:-all}"
case "$level" in
    all) tags=() ;;
    unit | integration | system | radio | build) tags=(--tag "$level") ;;
    *)
        echo "Usage: $0 [all|unit|integration|system|radio|build] [Twister options]" >&2
        exit 2
        ;;
esac
shift || true

# Build on the container's disk: bind mounts are several times slower on Windows.
work_dir="/tmp/twister/$level"
report_dir="$repo_dir/build/twister/$level"

cd "$(west topdir)"
result=0
# The board root must be absolute: Renode resolves the board's .resc file from it.
west twister \
    -T "$repo_dir/applications" -T "$repo_dir/tests" \
    --board-root "$repo_dir/boards" \
    -p native_sim -p nrf52840dk/nrf52840/renode \
    -p nrf52840dk/nrf52840 -p nrf52_bsim/native \
    "${tags[@]}" \
    -O "$work_dir" --clobber-output --inline-logs \
    "$@" || result=$?

# Keep the reports and logs in the repository, also when tests fail.
rm -rf "$report_dir"
mkdir -p "$report_dir"
if cd "$work_dir"; then
    find . -name CMakeFiles -prune -o -type f \
        \( -name 'twister*' -o -name '*.log' -o -name 'log.html' -o -name 'report.html' \) \
        -exec cp --parents {} "$report_dir" \;
fi
echo "Reports: build/twister/$level (twister.json, twister_report.xml, logs)"
exit "$result"
