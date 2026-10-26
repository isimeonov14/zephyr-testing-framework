*** Settings ***
Resource    ${KEYWORDS}
Suite Setup       Setup
Suite Teardown    Teardown
Test Setup        Reset Emulation
Test Teardown     Test Teardown
Test Timeout      90 seconds

*** Variables ***
${PLATFORM_SCRIPT}    ${CURDIR}/../renode_hardware_files/nrf52840_lsm6dso.resc

*** Test Cases ***
LSM6DSO Sensor API Over Renode I2C
    # Execute Command    include @${PLATFORM_SCRIPT}
    # Execute Command    sysbus LoadELF ${ELF}
    # Create Terminal Tester    sysbus.uart0
    Prepare Machine
    Start Emulation
    Wait For Line On Uart    IMU_SYS_TEST_START
    Wait For Line On Uart    WHO_AM_I: 0x6c
    Wait For Line On Uart    IMU_INIT_OK
    Wait For Line On Uart    accel:
    Wait For Line On Uart    gyro :
    Wait For Line On Uart    IMU_SAMPLE_OK
