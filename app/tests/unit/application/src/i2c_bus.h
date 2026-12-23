/** @file
 * @brief I2C bus driver function that CMock replaces in this test.
 */
#ifndef I2C_BUS_H_
#define I2C_BUS_H_

#include <zephyr/drivers/i2c.h>

/** @brief Same signature as the transfer function of a Zephyr I2C driver. */
int i2c_bus_transfer(const struct device *dev, struct i2c_msg *msgs, uint8_t num_msgs,
		     uint16_t addr);

#endif /* I2C_BUS_H_ */
