# Testing

Module integration tests, application unit tests, and the system test have separate entry points.

| Test scope | Definition | Platform | Harness |
| --- | --- | --- | --- |
| IMU module contracts | `app/modules/imu/tests/acquisition/testcase.yaml` | `native_sim` on Linux | `ztest` |
| Unity formatting and CMock application behavior | `app/tests/unity_cmock/*/testcase.yaml` | `native_sim` on Linux | `console` (Unity summary) |
| LSM6DSO application over emulated I2C | `app/testcase.yaml` | `nrf52840dk/nrf52840/renode` | `robot` |

## Module tests on Linux / Docker

The [Dev Container](container.md) includes the workspace, SDK, and test tools.
Use **Container: test IMU (native_sim)** in VS Code, or run:

```sh
cd /workspace
west twister -T zephyr-testing-framework/app/modules/imu/tests/acquisition \
  -p native_sim -O zephyr-testing-framework/build/container/tests/imu --inline-logs
```

For an independently prepared Linux environment, the following host instructions
use `build/tests/imu` instead.

Use a Linux environment with an initialized west workspace, a Linux-compatible
SDK/toolchain, Zephyr's Python test dependencies, and the host C toolchain and
libraries required by the selected `native_sim` target.

The supplied image already contains `.west`, `zephyr`, `nrf`, and dependency
modules. Only this repository is bind-mounted into it. Other container setups
must also provide the complete west workspace and a Linux toolchain.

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
`-O` selects the output directory. The single scenario runs all 11 acquisition
and formatting test cases. Its CMakeLists.txt registers the module using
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

## Unity and CMock application tests

The [Unity/CMock walkthrough](../app/tests/unity_cmock/README.md) documents every
case, from simple formatter assertions to direct Zephyr I2C mocks, injected output
buffers, callbacks, and retry/shutdown policy. Production application code and
the hardware overlay are reused without adding mock adapters to production.

In the container, from the repository root:

```sh
west twister -T app/tests/unity_cmock -p native_sim \
  -O build/container/tests/uc --short-build-path --inline-logs
```

Or use **Container: test Unity and CMock (native_sim)**. The pinned NCS SDK supplies
Unity and CMock through `CONFIG_UNITY=y`. The two scenarios use the console
harness; individual Unity function results appear in `handler.log`, while
Twister's JSON/JUnit reports summarize the scenarios. These tests do not run
Renode or perform real I2C transactions.

## Application system test

The application-level Robot test is kept in `app/tests/system/renode/imu.robot`.
It boots the application in Renode, checks the LSM6DSO identity, and verifies the
sample-output protocol. It is independent of the Linux module-test command above.

In the supplied container, run `./scripts/run-demo.sh` from the repository root.
It selects this scenario, preserves reports in `build/container/tests/system`,
and returns Twister's exit code. See [Container development](container.md) for
the report layout.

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
