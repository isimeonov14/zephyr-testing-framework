# Zephyr Testing Framework

## What is this?

A small, ready-to-use example of modular [Zephyr](https://zephyrproject.org) applications that
are tested without hardware. Use it to learn the tools, or copy it as the starting point for your
own application.

The example has two applications for the nRF52840:

- [Sensor node](applications/sensor_node/README.md): reads an LSM6DSO motion sensor (IMU) and
  streams the samples over BLE.
- [Receiver](applications/receiver/README.md): connects to the sensor node and prints the samples.

The BLE link is not encrypted: anyone nearby can read the data.

[Twister](https://docs.zephyrproject.org/latest/develop/twister/index.html), Zephyr's test
runner, builds and runs all tests:

| Level | Question it answers | Tools |
| --- | --- | --- |
| [Unit](tests/unit) | Does one piece of code work on its own? | Unity, CMock |
| [Integration](tests/integration) | Does a module work with the real Zephyr kernel? | Ztest |
| [System](tests/system) | Does the complete firmware work on emulated boards, from the sensor to the receiver? | Renode, Robot Framework |
| [Radio](tests/radio) | Do two devices communicate, also after a lost connection? | BabbleSim |

Planned: running all tests in GitHub Actions.

## Set it up

You need Docker on an x86-64 Windows or Linux machine. The image contains Zephyr and all tools;
building it the first time downloads several GB.

**With VS Code:** install the *Dev Containers* extension, open this folder, and run
**Dev Containers: Reopen in Container**.

**Without VS Code:** build the image, then open a shell in it (Bash or PowerShell):

```sh
docker build --platform linux/amd64 -f docker/Dockerfile -t zephyr-testing-framework:dev .
docker run --rm -it -v "${PWD}:/workspace/zephyr-testing-framework" zephyr-testing-framework:dev bash
```

## Use it

Run the tests inside the container:

```sh
bash scripts/run-tests.sh                # all tests
bash scripts/run-tests.sh unit           # or: integration, system, radio, build
```

Reports are written to `build/twister/`.

To build your own application on top of it:

1. Replace the code in `applications/` and `modules/` with your own. Keep one module per
   responsibility.
2. Describe your hardware in `applications/sensor_node/app.overlay` and `boards/`.
3. Copy the test closest to what you need and adapt it: see [Writing tests](docs/testing.md).

## Repository layout

```text
applications/           One folder per application
modules/                Reusable modules, shared by applications and tests
tests/                  Unit, integration, system and radio tests
boards/                 nRF52840 DK variant for Renode
docker/                 Container image with all tools
docs/                   Guides and Doxygen configuration
scripts/run-tests.sh    Runs the tests
west.yml                Zephyr version and dependencies
```

`modules/unity_cmock` does not contain Unity or CMock. West downloads both from ThrowTheSwitch,
but they have no Zephyr support of their own, so this module adds it.

## Learn more

- [Writing tests](docs/testing.md): how each example works and how to add your own
- [Building and debugging](docs/building.md): firmware, container and versions
- Modules: [IMU](modules/imu/README.md), [BLE stream](modules/ble_stream/README.md) and
  [fake IMU](modules/fake_imu/README.md)
- API reference: run `cd docs && doxygen`, then open `docs/_build/html/index.html`
