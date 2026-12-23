# Fake IMU driver

A Zephyr sensor driver without hardware, for simulated boards that have no I2C or SPI. Sample *n*
reads acceleration *n*, *n+1*, *n+2* and rotation *-n*, *-n-1*, *-n-2*, so a test knows what to expect.

Add a devicetree node with `compatible = "vnd,fake-imu"` to use it. See
`applications/sensor_node/boards/nrf52_bsim.overlay`.
