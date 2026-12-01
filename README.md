# Zephyr Testing Framework

This is a repository that provides a reference framework for building and testing modular Zephyr applications without the need of physical hardware, while giving the basis for automatic CI on github.

## What one can expect to see here?

- Portable Zephyr applciation that reads an **ST-LMS6DSO** IMU continously.
- Example of modular Zephyr development structure that enables ease of testing.
- The utilization of the **Twister** test runner for various harnesses.
- Hardware Emulation of the complete system through **Renode**. 
- Examples of using **Cmock** and **Unity**
- Examples of using **Ztest** 
- Automated testing through **GitHub Actions**

The goal is to demonstrate how these tools fit into one development workflow,
from isolated C unit tests to module integration and complete application tests.
Each approach has a runnable example, clear configuration, documented
commands, and an explanation of what it verifies and where its limits are.

The repository is under active development. Ztest, Renode, Unity, and CMock
examples are present. Automated CI and prebuilt image publishing remain future work.

## What this repository explores?

These tools serve different roles and can be combined:

| Approach | Role | Intended use in this repository | Current status |
| --- | --- | --- | --- |
| Ztest + `native_sim` | Zephyr test framework running in a host-native Zephyr environment | Test module contracts, kernel interactions, and error handling using controlled dependencies | IMU acquisition suite runnable in the Dev Container |
| Renode + Robot Framework | Hardware emulation with scripted system checks | Run target firmware against emulated peripherals and verify application behavior | LSM6DSO application system test present |
| Unity | C unit-test framework | Test focused C functions and logic with minimal dependencies | Real formatter assertions on `native_sim` |
| CMock | Generator of C mocks and stubs from header interfaces | Control dependency responses and verify interactions in isolated tests, alongside Unity | Direct Zephyr I2C mocks and application behavior tests |

Twister currently provides test discovery, build orchestration, execution, and
reports for the Ztest, Unity/CMock, and Robot scenarios. Ztest and Unity define tests and
assertions; CMock supplies test doubles; `native_sim` and Renode provide execution
environments. They address different parts of the testing workflow.

The IMU module's Ztest suite uses hand-written fake sensor devices. Separate
application unit tests use CMock-generated mocks. The Dev Container supports all
these entry points; see [Testing](docs/testing.md) for their scope and commands.

## Example: a modular IMU application

The current example reads an LSM6DSO accelerometer and gyroscope through Zephyr's
sensor API. Application code handles startup, polling, failure policy, and console
output. A reusable IMU module handles sample acquisition and fixed-point formatting.

This gives the testing approaches concrete behavior to exercise:

- **Module tests:** initialization, units, conversion limits, error propagation,
  unchanged output after failed reads, independent instances, and concurrency.
- **System tests:** application startup, sensor identity, driver and devicetree
  integration, and sample output through an emulated I2C sensor.
- **Isolated unit tests:** formatting and application decisions with
  controlled dependencies, using Unity and CMock.

The IMU is the first example used to develop the testing workflow. The repository's
purpose extends to testing other Zephyr modules and applications with the same
patterns.

## Repository layout

```text
zephyr-testing-framework/
|-- app/
|   |-- include/application.h   # Application entry point
|   |-- src/
|   |   |-- main.c              # Calls app_run()
|   |   `-- application.c       # Board access, polling, and console output
|   |-- modules/imu/
|   |   |-- include/imu.h       # Public acquisition and formatting API
|   |   |-- src/imu.c           # Acquisition and formatting implementation
|   |   |-- tests/acquisition/  # Standalone Ztest application
|   |   |-- zephyr/module.yml   # Zephyr module registration
|   |   |-- CMakeLists.txt
|   |   `-- Kconfig
|   |-- tests/system/renode/
|   |   `-- imu.robot          # Application system-test scenario
|   |-- tests/unity_cmock/     # Unity basics, direct I2C mocks, application policy
|   |-- app.overlay            # Sensor hardware configuration
|   |-- CMakeLists.txt
|   |-- Kconfig
|   |-- prj.conf
|   `-- testcase.yaml          # Twister configuration for the application system test
|-- boards/                    # Custom Renode board variant and emulation support
|-- docs/                      # Build/test guides and Doxygen configuration
|-- docker/                    # Image and Python tool version pins
|-- .devcontainer/             # VS Code container configuration
|-- scripts/run-demo.sh        # One-command Twister + Renode + Robot demo
|-- requirements.txt           # Existing project Python dependency list
`-- west.yml                   # NCS/Zephyr workspace manifest
```

Tests live with the code they verify: reusable module tests stay inside the module,
and application system tests stay inside the application. The IMU module retains
its own CMake, Kconfig, and Zephyr metadata so it can be extracted independently.

## Getting started

Install Docker (Linux containers), VS Code, and its Dev Containers extension.
The image currently targets x86-64 Windows and Linux hosts.

1. Clone this repository and open its root folder in VS Code.
2. Run **Dev Containers: Reopen in Container**. The first image build downloads
   the pinned SDK, tools, and west dependencies; subsequent opens reuse them.
3. In the container terminal, run:

   ```sh
   ./scripts/run-demo.sh
   ```

4. Inspect `build/container/tests/system/twister.json`, `twister.xml`, and the
   per-scenario Robot `report.html` and `log.html` files. These remain on the host.

### Or if working in VS Code, there are prepared shortcuts for the demo: 

Use **Terminal: Run Task** for firmware builds, the Renode demo, native_sim module
tests, Unity/CMock tests, or Doxygen generation. **Ctrl+Shift+B** builds the firmware.
See [Container development](docs/container.md) for setup, debugging, image
management, and a Docker-only alternative. No host west workspace is required.

### For development with an existing host SDK installation:

1. Read [Building the application](docs/building.md) for the workspace layout,
   firmware build command, and Windows toolchain launcher.
2. Follow [Testing](docs/testing.md) to run the module suite on Linux with
   `native_sim`, or select the application system test with Renode and Robot.
3. Read the [application overview](app/README.md) and
   [IMU module contracts](app/modules/imu/README.md) to understand what is under test.
4. Follow [Documentation generation](docs/documentation.md) to build the Doxygen API
   reference locally.

## Integration goals

The next goals are to demonstrate the capaibility of various testing tools in a Zephyr workflow that make native host testing extremly useful and complementary to HIL testing.

### What to look for?
- Many examples of tool utilizations, such as hardware emulation, radio simulations and their integration with a test runner, such as Twister.
- Compare isolation, execution time, setup effort, and fault coverage across approaches.
- Extend application tests beyond startup and output markers to behavior and failure cases.
- Add automated CI execution and publish a prebuilt development image later.

Each new example should identify the code under test, which dependencies are real
or replaced, how to run it, and what its result establishes. Emulation and host
execution complement physical hardware validation; they do not establish electrical
behavior, real sensor timing, or power consumption.

## Generated outputs

| Output | Location relative to this repository |
| --- | --- |
| Container firmware and compilation database | `build/container/app/` |
| Container module test builds and reports | `build/container/tests/imu/` |
| Container Unity/CMock builds and reports | `build/container/tests/uc/` |
| Container system-test builds and reports | `build/container/tests/system/` |
| Existing host builds and test reports | `build/app/`, `build/tests/` |
| Generated Doxygen HTML | `docs/_build/html/` |

These directories are ignored by Git and are created by the corresponding tools.
Documentation sources and configuration are committed; generated HTML is not.
Container IntelliSense uses `build/container/app/compile_commands.json` after
the first firmware build. Container and host CMake caches are kept separately.

`west.yml` pins the NCS commit used by the working application. The Dockerfile
pins Zephyr SDK and Renode releases; the image records its resolved west manifest
and Python package versions under `/opt/ztf/`.

## Tool references

- [Zephyr Ztest](https://docs.zephyrproject.org/latest/develop/test/ztest.html)
- [Zephyr Twister](https://docs.zephyrproject.org/latest/develop/twister/index.html)
- [Renode testing with Robot Framework](https://renode.readthedocs.io/en/latest/introduction/testing.html)
- [Unity](https://www.throwtheswitch.org/unity)
- [CMock](https://www.throwtheswitch.org/cmock)
