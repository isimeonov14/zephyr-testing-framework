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
# Windows bind mounts often report executable files but reject chmod as non-root.
# Linux checkouts without the executable bit can be fixed by their owning user.
if [[ ! -x "$repo_dir/scripts/run-demo.sh" ]]; then
    chmod +x "$repo_dir/scripts/run-demo.sh"
fi
printf 'Ready: source %s\nSDK workspace: %s\n' "$repo_dir" "$(west topdir)"
printf 'Run ./scripts/run-demo.sh. No west update is needed.\n'
