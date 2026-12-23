# Zephyr Testing Framework

## What is this?

A small, ready-to-use example of a modular [Zephyr](https://zephyrproject.org) application
that is tested at every level without hardware. Use it to learn the tools, or copy it as the
starting point for your own application.

The example reads an LSM6DSO motion sensor (IMU) over I2C on an nRF52840.
[Twister](https://docs.zephyrproject.org/latest/develop/twister/index.html), Zephyr's test
runner, builds and runs all tests:

| Level | Question it answers | Tools |
| --- | --- | --- |
| [Unit](app/tests/unit) | Does one piece of code work on its own? | Unity, CMock |
| [Integration](app/tests/integration) | Does a module work with the real Zephyr kernel? | Ztest |
| [System](app/tests/system) | Does the complete firmware work on an emulated board? | Renode, Robot Framework |

Planned: a two-device radio test with BabbleSim, and running all tests in GitHub Actions.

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
bash scripts/run-tests.sh unit           # or: integration, system
```

Reports are written to `build/twister/`.

To build your own application on top of it:

1. Replace `app/src` and `app/modules/imu` with your code. Keep one module per responsibility.
2. Describe your hardware in `app/app.overlay` and `boards/`.
3. Copy the test closest to what you need and adapt it: see [Writing tests](docs/testing.md).

## Repository layout

```text
app/                    The application
|-- src/, include/      Application code
|-- modules/imu/        Reusable IMU module
`-- tests/              Unit, integration and system tests
boards/                 nRF52840 DK variant for Renode
docker/                 Container image with all tools
docs/                   Guides and Doxygen configuration
modules/unity_cmock/    Connects Unity and CMock to Zephyr's build
scripts/run-tests.sh    Runs the tests
west.yml                Zephyr version and dependencies
```

`modules/unity_cmock` does not contain Unity or CMock. West downloads both from ThrowTheSwitch,
but they have no Zephyr support of their own, so this module adds it.

## Learn more

- [Writing tests](docs/testing.md): how each example works and how to add your own
- [Building and debugging](docs/building.md): firmware, container and versions
- [Application](app/README.md) and [IMU module](app/modules/imu/README.md)
- API reference: run `cd docs && doxygen`, then open `docs/_build/html/index.html`
