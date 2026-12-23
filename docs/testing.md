# Writing tests

```sh
bash scripts/run-tests.sh                 # all tests
bash scripts/run-tests.sh unit            # one level: unit, integration, system, radio or build
bash scripts/run-tests.sh unit -v         # extra options go to Twister
```

Reports are in `build/twister/<level>/`: `twister_report.xml` (JUnit), `twister.json`, and a
`build.log` and `handler.log` (console output) for each test. Radio tests write
`twister_harness.log` instead of `handler.log`.

## Which level?

Use the lowest level that can answer your question. Lower levels are faster and easier to debug.

| You want to test | Level | Example to copy |
| --- | --- | --- |
| A function without dependencies | Unit, Unity | `tests/unit/imu` |
| Decisions and error handling, with dependencies replaced | Unit, Unity and CMock | `tests/unit/sensor_node` |
| A module with real threads, mutexes or devices | Integration, Ztest | `tests/integration/imu` |
| The complete firmware with its real drivers | System, Renode | `tests/system/sensor_node.robot` |
| The complete system, from the sensor to the receiver | System, Renode | `tests/system/streaming.robot` |
| A module that talks to another device | Radio, BabbleSim | `tests/radio/ble_stream` |
| Two applications when the radio link fails | Radio, BabbleSim | `tests/radio/streaming` |

Each unit and integration test is a small Zephyr application:

```text
CMakeLists.txt    What to build and what to mock
prj.conf          Zephyr options
testcase.yaml     How Twister runs it; the tag sets the level
src/main.c        The tests
```

## Unit tests with Unity and CMock

Unity provides the assertions. Every function named `test_*` runs automatically.

```c
void test_rejects_missing_buffer(void)
{
	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, NULL, 13));
}
```

CMock reads a header and generates a fake version of every function in it. Two lines in
`CMakeLists.txt` set this up:

```cmake
unity_test(src/main.c)       # Build the tests
cmock_mock(path/to/imu.h)    # Generate mock_imu.h
```

Do not also compile the real implementation of a mocked header. The test then decides what
each function returns:

```c
#include "mock_imu.h"

imu_read_ExpectAnyArgsAndReturn(-EIO);    /* Expect one call and return -EIO */
```

A test fails if an expected call is missing or an unexpected call is made. The sensor node
example has one test for each common feature:

| To do this | Use |
| --- | --- |
| Return a chosen value | `f_ExpectAnyArgsAndReturn(value)` |
| Check the arguments too | `f_ExpectAndReturn(args, value)` |
| Ignore one argument | `f_IgnoreArg_name()` |
| Return different values in sequence | Repeat the expectation |
| Fill an output parameter | `f_ReturnThruPtr_name(&value)` |
| Fill an output array | `f_ReturnArrayThruPtr_name(array, length)` |
| Allow any number of calls | `f_IgnoreAndReturn(value)` |
| Run your own function instead | `f_Stub(function)` |

**Mock your modules, not Zephyr.** Zephyr headers contain inline functions and macros that CMock
cannot mock. The sensor node calls Zephyr's drivers and Bluetooth only through `imu.h` and
`ble_stream.h`, so mocking these two headers is enough.

Twister reports each Unity program as one test case. The result of each `test_*` function is
in its `handler.log`.

## Integration tests with Ztest

Ztest is Zephyr's own test framework. The IMU suite runs the real module, kernel mutexes and
threads against fake sensor devices. The fakes return chosen values and errors, so the suite can
check unit conversion, error handling and concurrent access.

## System tests with Renode

Renode emulates the nRF52840 and the sensor, and runs firmware compiled for the real chip. The Robot
Framework tests wait for lines on the emulated UART:

- `sensor_node.robot` starts one board and checks that it reads the sensor and advertises.
- `streaming.robot` starts both boards and connects them over BLE. It sets the values that the
  emulated sensor measures and checks that the receiver prints them.

To add or change a test:

- `testcase.yaml` in each application connects the firmware to its Robot test. For a second board, list
  its scenario in `required_applications`.
- `boards/nordic/nrf52840dk/support/` describes the emulated hardware.
- `log.html` in the report folder shows each step of the test.

## Radio tests with BabbleSim

BabbleSim simulates the radio. Each device is a normal Linux program that contains the firmware, and
simulated time runs faster than real time. A radio test has three parts:

1. **One image per device.** A `build_only` scenario in a `testcase.yaml` builds it, and
   `bsim_exe_name` names the program.
2. **A scenario that runs them together.** It has `build: false` and lists the images in
   `required_applications`.
3. **Shell scripts in `tests_scripts/`.** Each script starts the devices and the radio, and is one
   test case. It passes if it exits with 0.

There are two ways to check the result:

| Example | Images | Who checks |
| --- | --- | --- |
| `tests/radio/ble_stream` | Small test programs that use only the module | The devices, with `TEST_ASSERT` and `TEST_PASS` |
| `tests/radio/streaming` | The real applications, unchanged | The script, by comparing console output |

`reconnects_after_lost_connection.sh` shows how to cut the radio link during a test.

New scripts must be executable: `git add --chmod=+x <script>`. Files whose names start with `_` are
helpers, not tests.

## Build checks

`run-tests.sh build` compiles both applications for the nRF52840 DK without running them.
