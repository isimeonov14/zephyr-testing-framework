#!/usr/bin/env bash
# Lightweight Dev Container initialization: no downloads or dependency updates.
set -euo pipefail
repo_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"

if ! cmp -s "$repo_dir/west.yml" /opt/ztf/west.yml; then
    echo 'west.yml differs from the image. Run Dev Containers: Rebuild Container.' >&2
    exit 1
fi

for tool in west cmake ninja arm-zephyr-eabi-gcc renode renode-test ruby; do
    command -v "$tool" >/dev/null
done
test -d "${ZEPHYR_BASE:?}/include"
test -d "${ZEPHYR_SDK_INSTALL_DIR:?}"
test -x "${BSIM_OUT_PATH:?}/bin/bs_2G4_phy_v1"
test -d "${BSIM_COMPONENTS_PATH:?}"
printf 'Ready: source %s\nSDK workspace: %s\n' "$repo_dir" "$(west topdir)"
printf 'Run the tests with: bash scripts/run-tests.sh\n'
