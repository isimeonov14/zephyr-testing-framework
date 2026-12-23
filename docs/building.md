# Building and debugging

All commands run inside the container, from the repository root.

## Build the firmware

```sh
west build --no-sysbuild -b nrf52840dk/nrf52840 -d build/container/sensor_node applications/sensor_node
```

For the second application, use `receiver` instead of `sensor_node`. Use
`-b nrf52840dk/nrf52840/renode` for the emulated board. In VS Code, **Ctrl+Shift+B** builds
the emulated board. **Terminal: Run Task** lists the test and documentation tasks.

## Debug in Renode

Build for the emulated board, then start Renode with `renode --console --disable-xwt` and enter:

```text
$elf=@/workspace/zephyr-testing-framework/build/container/sensor_node/zephyr/zephyr.elf
include @/workspace/zephyr-testing-framework/boards/nordic/nrf52840dk/support/nrf52840_lsm6dso.resc
machine StartGdbServer 3333 true
```

In VS Code, start **Container: attach to Renode GDB (3333)** and set your breakpoints.

## What is in the container

| Component | Version is set in |
| --- | --- |
| Zephyr v4.5.0, BabbleSim, Unity and CMock | `west.yml` |
| Ubuntu 24.04, Zephyr SDK 1.0.1, Renode 1.17.0 | `docker/Dockerfile` |
| west, Robot Framework | `docker/requirements.txt` |

The project uses upstream Zephyr because Twister in v4.5 can run BabbleSim simulations. `west.yml`
imports only the modules this project needs. If your application needs another one, for example
`mbedtls`, add it to `name-allowlist`.

Zephyr and its modules are part of the image, in `/workspace`. Your checkout is mounted at
`/workspace/zephyr-testing-framework`, so edits need no image rebuild. After changing `west.yml`
or `docker/`, rebuild the image: **Dev Containers: Rebuild Container**, or `docker build` again.
Do not run `west update` in a running container; its changes are lost with the container.
