# Zephyr Testing Framework

A practical reference for testing Zephyr-based embedded software. This repository
explores and integrates complementary approaches: **Ztest with native_sim**,
**Renode emulation**, **Unity**, and **CMock**.

The goal is to demonstrate how these tools fit into one development workflow,
from isolated C unit tests to module integration and complete application tests.
Each approach should have a runnable example, clear configuration, documented
commands, and an explanation of what it verifies and where its limits are.

The repository is under active development. Ztest and Renode examples are present;
Unity and CMock integration are planned. The aim is a complete testing reference,
not a claim that every approach is already implemented.

## What this repository explores

These tools serve different roles and can be combined:

| Approach | Role | Intended use in this repository | Current status |
| --- | --- | --- | --- |
| Ztest + `native_sim` | Zephyr test framework running in a host-native Zephyr environment | Test module contracts, kernel interactions, and error handling using controlled dependencies | IMU acquisition suite and Linux execution configuration present |
| Renode + Robot Framework | Hardware emulation with scripted system checks | Run target firmware against emulated peripherals and verify application behavior | LSM6DSO application system test present |
| Unity | C unit-test framework | Test focused C functions and logic with minimal dependencies | Planned |
| CMock | Generator of C mocks and stubs from header interfaces | Control dependency responses and verify interactions in isolated tests, alongside Unity | Planned |

Twister currently provides test discovery, build orchestration, execution, and
reports for the Ztest and Robot scenarios. Ztest and Unity define tests and
assertions; CMock supplies test doubles; `native_sim` and Renode provide execution
environments. They address different parts of the testing workflow.

The existing IMU tests use hand-written fake sensor devices. They do not yet use
CMock. Providing a `native_sim` configuration is also separate from validating it
in a particular Linux or Docker environment; run the suite in your environment
and inspect its reports.

## Shared example: a modular IMU application

The current example reads an LSM6DSO accelerometer and gyroscope through Zephyr's
sensor API. Application code handles startup, polling, failure policy, and console
output. A reusable IMU module handles sample acquisition and fixed-point formatting.

This gives the testing approaches concrete behavior to exercise:

- **Module tests:** initialization, units, conversion limits, error propagation,
  unchanged output after failed reads, independent instances, and concurrency.
- **System tests:** application startup, sensor identity, driver and devicetree
  integration, and sample output through an emulated I2C sensor.
- **Future isolated unit tests:** formatting and application decisions with
  controlled dependencies, using Unity and CMock.

The IMU is the first example used to develop the testing workflow. The repository's
purpose extends to testing other Zephyr modules and applications with the same
patterns.

## Repository layout

```text
zephyr-testing-framework/
|-- app/
|   |-- src/                    # Application startup, board access, polling, telemetry
|   |-- modules/imu/
|   |   |-- include/imu/        # Public API and Doxygen comments
|   |   |-- src/                # Acquisition and formatting
|   |   |-- tests/acquisition/  # Standalone Ztest application
|   |   |-- zephyr/module.yml   # Zephyr module registration
|   |   |-- CMakeLists.txt
|   |   `-- Kconfig
|   |-- tests/system/renode/
|   |   `-- imu.robot          # Application system-test scenario
|   |-- app.overlay            # Sensor hardware configuration
|   |-- CMakeLists.txt
|   |-- Kconfig
|   |-- prj.conf
|   `-- testcase.yaml          # Twister configuration for the application system test
|-- boards/                    # Custom Renode board variant and emulation support
|-- docs/                      # Build/test guides and Doxygen configuration
|-- requirements.txt           # Existing project Python dependency list
`-- west.yml                   # NCS/Zephyr workspace manifest
```

Tests live with the code they verify: reusable module tests stay inside the module,
and application system tests stay inside the application. The IMU module retains
its own CMake, Kconfig, and Zephyr metadata so it can be extracted independently.

## Getting started

This is a manifest repository inside an initialized west workspace containing
`zephyr/`, `nrf/`, and their dependencies. Use a matching SDK/toolchain environment.
The commands in the guides run from the **west workspace root**, one directory
above this repository, and assume its directory is named `zephyr-testing-framework`.

1. Read [Building the application](docs/building.md) for the workspace layout,
   firmware build command, and Windows toolchain launcher.
2. Follow [Testing](docs/testing.md) to run the module suite on Linux with
   `native_sim`, or select the application system test with Renode and Robot.
3. Read the [application overview](app/README.md) and
   [IMU module contracts](app/modules/imu/README.md) to understand what is under test.
4. Follow [Documentation generation](docs/documentation.md) to build the Doxygen API
   reference locally.

For Docker-based testing, use a prepared Linux container with the complete west
workspace and a Linux-compatible toolchain. A ready-to-run Docker image or
Dev Container configuration is not currently supplied by this repository.

Twister discovers tests recursively. Because `app` also contains module tests,
select the intended test directory, platform, and scenario explicitly rather
than assuming every test runs on the same target. The testing guide gives commands
for each supported entry point.

## Integration goals

The next steps toward a complete testing workflow are:

- Add Unity examples for isolated C logic.
- Add CMock-generated mocks to exercise dependency failures and interaction contracts.
- Compare isolation, execution time, setup effort, and fault coverage across approaches.
- Extend application tests beyond startup and output markers to behavior and failure cases.
- Provide a reproducible Linux/Docker environment and automated CI execution with reports.

Each new example should identify the code under test, which dependencies are real
or replaced, how to run it, and what its result establishes. Emulation and host
execution complement physical hardware validation; they do not establish electrical
behavior, real sensor timing, or power consumption.

## Generated outputs

| Output | Location relative to this repository |
| --- | --- |
| Application firmware and compilation database | `build/app/` |
| Module test builds and reports | `build/tests/imu/` |
| Application system-test builds and reports | `build/tests/system/` |
| Generated Doxygen HTML | `docs/_build/html/` |

These directories are ignored by Git and are created by the corresponding tools.
Documentation sources and configuration are committed; generated HTML is not.
VS Code reads `build/app/compile_commands.json` after the first firmware build.

The manifest currently tracks NCS `main`. Reproducible test results require
recording the SDK revision and tool versions; a stable reference or CI release
should use a reviewed, immutable SDK pin.

## Tool references

- [Zephyr Ztest](https://docs.zephyrproject.org/latest/develop/test/ztest.html)
- [Zephyr Twister](https://docs.zephyrproject.org/latest/develop/twister/index.html)
- [Renode testing with Robot Framework](https://renode.readthedocs.io/en/latest/introduction/testing.html)
- [Unity](https://www.throwtheswitch.org/unity)
- [CMock](https://www.throwtheswitch.org/cmock)
