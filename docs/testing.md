# Testing

The module tests and application system test have separate entry points.

| Test scope | Definition | Platform | Harness |
| --- | --- | --- | --- |
| IMU module contracts | `app/modules/imu/tests/acquisition/testcase.yaml` | `native_sim` on Linux | `ztest` |
| LSM6DSO application over emulated I2C | `app/testcase.yaml` | `nrf52840dk/nrf52840/renode` | `robot` |

## Module tests on Linux / Docker

Use a Linux environment with an initialized west workspace, a Linux-compatible
SDK/toolchain, Zephyr's Python test dependencies, and the host C toolchain and
libraries required by the selected `native_sim` target.

For Docker, expose the **whole west workspace** to the container, including
`.west`, `zephyr`, `nrf`, dependency modules, and this repository. Mounting only
the application repository is insufficient for the existing west workspace.
The Windows compiler executables are not the Linux toolchain. This repository
does not currently provide a ready-to-run Dockerfile; the commands assume your
container environment is already prepared.

Run from the west workspace root inside that environment. For example, if mounted
at `/work/zephyr_workspace`:

```sh
cd /work/zephyr_workspace
west twister \
  -T zephyr-testing-framework/app/modules/imu/tests/acquisition \
  -p native_sim \
  -O zephyr-testing-framework/build/tests/imu \
  --inline-logs
```

`-T` selects the test source directory, `-p` selects the execution platform, and
`-O` selects the output directory. The two scenarios exercise acquisition with
formatting enabled and disabled. Their CMakeLists.txt registers the module using
a relative path, so the module and its tests remain portable as a directory.

These tests build Zephyr and fake sensor devices. The fake drivers supply values
and errors while the real module performs sensor dispatch, conversion, and mutex
synchronization. They do not need a physical IMU or Renode.

The suite covers initialization, signed units, conversion limits, error
propagation, unchanged output on failure, independent sensor instances, concurrent
readers, and formatting boundaries/capacity. The YAML's `integration_platforms`
selects `native_sim` when using `--integration`; the command above selects it
explicitly with `-p`.

Read `build/tests/imu/twister.json`, `twister.xml`, and the per-scenario build and
handler logs for results. When reusing an output path, Twister may preserve the
previous run under a numbered sibling directory. These are generated reports,
not additional source tests.

## Application system test

The original application-level Robot test is kept in `tests/renode/robot`.
It boots the application in Renode, checks the LSM6DSO identity, and verifies the
sample-output protocol. It is independent of the Linux module-test command above.

In a matching SDK environment with Renode and Robot installed, from the workspace
root:

```sh
west twister -T zephyr-testing-framework/app \
  -s renode.i2c.sensor \
  --board-root zephyr-testing-framework/boards \
  -p nrf52840dk/nrf52840/renode \
  -O zephyr-testing-framework/build/tests/system
```

The explicit `-s renode.i2c.sensor` matters: module tests now live underneath `app`
too, and Twister discovers tests recursively. The scenario filter selects only
the application system test.

The temporary `tests/imu_renode` wrapper has been removed. This layout cleanup
does not execute either test suite; run the Linux module tests in your prepared
container to validate that platform.
