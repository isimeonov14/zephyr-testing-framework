*** Settings ***
Documentation     The complete system: two emulated nRF52840 boards run the real firmware. The sensor
...               node reads an LSM6DSO over I2C and streams the samples over BLE to the receiver.
Resource          ${KEYWORDS}
Suite Setup       Setup
Suite Teardown    Teardown
Test Setup        Reset Emulation
Test Teardown     Test Teardown
Test Timeout      90 seconds

*** Variables ***
# Twister passes the receiver as ELF. It builds the sensor node next to it.
${SENSOR_NODE_ELF}    ${ELF.replace('receiver/system.streaming', 'sensor_node/system.sensor_node')}

*** Test Cases ***
Receiver Gets The Values Measured By The Sensor
    Execute Command    emulation CreateBLEMedium "ble"
    # BLE needs both boards to stay within 10 microseconds of each other.
    Execute Command    emulation SetGlobalQuantum "0.00001"
    ${receiver}=       Create Board    receiver       ${ELF}
    ${sensor_node}=    Create Board    sensor_node    ${SENSOR_NODE_ELF}

    Start Emulation
    # The driver resets the sensor at startup, which clears values set earlier.
    Wait For Line On Uart    IMU_INIT_OK    testerId=${sensor_node}
    Wait For Line On Uart    Subscribed     testerId=${receiver}

    # The receiver prints micro-m/s^2 and micro-rad/s. The emulated sensor's scale is slightly low,
    # so 1 g arrives as 9.801 m/s^2 instead of 9.807.
    Set Sensor    acceleration=0.1 -0.2 1    rotation=10 -20 30
    Wait For Sample    ${receiver}    accel=979860,-1960319,9801001 gyro=174554,-349109,523664

    Set Sensor    acceleration=1 0 0    rotation=0 0 0
    Wait For Sample    ${receiver}    accel=9801001,0,0 gyro=0,0,0

*** Keywords ***
Create Board
    [Documentation]    Create a board that runs the given firmware, and return its console.
    [Arguments]    ${name}    ${elf}
    # Renode variables belong to the selected board, so deselect the previous one.
    Execute Command    mach clear
    Execute Command    $name = "${name}"
    Execute Command    $elf = ${elf}
    Execute Command    include ${RESC}
    Execute Command    connector Connect sysbus.radio ble
    ${console}=    Create Terminal Tester    ${UART}    machine=${name}    timeout=10
    RETURN    ${console}

Set Sensor
    [Documentation]    Set the measured acceleration in g and rotation in degrees per second.
    [Arguments]    ${acceleration}    ${rotation}
    Execute Command    mach set "sensor_node"
    Execute Command    sysbus.twi0.lsm6dso FeedAccelerationSample ${acceleration}
    Execute Command    sysbus.twi0.lsm6dso FeedAngularRateSample ${rotation}

Wait For Sample
    [Documentation]    Wait until the console prints a received sample with these values.
    [Arguments]    ${console}    ${values}
    Wait For Line On Uart    IMU_RECEIVED seq=\\d+ ${values}    testerId=${console}    treatAsRegex=true
