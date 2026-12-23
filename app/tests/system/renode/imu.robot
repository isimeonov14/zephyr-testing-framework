*** Settings ***
Documentation     Boot the real firmware on an emulated nRF52840 with an LSM6DSO on I2C.
Resource          ${KEYWORDS}
Suite Setup       Setup
Suite Teardown    Teardown
Test Setup        Reset Emulation
Test Teardown     Test Teardown
Test Timeout      90 seconds

*** Test Cases ***
Application Reads Samples From Emulated Sensor
    Prepare Machine
    Start Emulation
    Wait For Line On Uart    IMU_SYS_TEST_START
    Wait For Line On Uart    WHO_AM_I: 0x6c
    Wait For Line On Uart    IMU_INIT_OK
    Wait For Line On Uart    IMU_SAMPLE_OK
