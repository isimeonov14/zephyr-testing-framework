*** Settings ***
Documentation     Boot the real sensor node firmware on an emulated nRF52840 with an LSM6DSO on I2C.
Resource          ${KEYWORDS}
Suite Setup       Setup
Suite Teardown    Teardown
Test Setup        Reset Emulation
Test Teardown     Test Teardown
Test Timeout      90 seconds

*** Test Cases ***
Sensor Node Reads Samples While Advertising
    Prepare Machine
    Start Emulation
    Wait For Line On Uart    SENSOR_NODE_START
    Wait For Line On Uart    IMU_INIT_OK
    Wait For Line On Uart    ble_stream: Advertising
    Wait For Line On Uart    IMU_SAMPLE_OK
