/* MLX90614 read over raw I2C (SMBus "read word" with PEC). */

#include "mlx90614.h"

#include <errno.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/crc.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(mlx90614, LOG_LEVEL_INF);

/* Find the sensor node by what it is (its compatible) rather than by a
 * label. Fail the build with a clear message if the overlay lacks it. */
#if !DT_HAS_COMPAT_STATUS_OKAY(melexis_mlx90614)
#error "No enabled melexis,mlx90614 node in the devicetree (check the board overlay)"
#endif
#define MLX_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(melexis_mlx90614)

/* i2c_dt_spec bundles the bus device + the sensor's address, both taken
 * from the devicetree at compile time. */
static const struct i2c_dt_spec mlx = I2C_DT_SPEC_GET(MLX_NODE);

/* RAM registers (datasheet: RAM access opcode 0x00 | address). */
#define REG_TA    0x06 /* ambient */
#define REG_TOBJ1 0x07 /* object 1 */

/* Bit 15 of a temperature word is the sensor's error flag. */
#define ERROR_FLAG BIT(15)

int mlx90614_init(void)
{
	if (!i2c_is_ready_dt(&mlx)) {
		LOG_ERR("I2C bus %s not ready", mlx.bus->name);
		return -ENODEV;
	}
	return 0;
}

/* One SMBus read-word: write the register number, repeated start, then read
 * 3 bytes: data LSB, data MSB, PEC. */
static int read_word(uint8_t reg, uint16_t *out)
{
	uint8_t rx[3];
	int err = i2c_write_read_dt(&mlx, &reg, 1, rx, sizeof(rx));

	if (err) {
		LOG_DBG("reg 0x%02x: I2C error %d", reg, err);
		return -EIO;
	}

	/* PEC is CRC-8 (polynomial 0x07, init 0) over every byte on the wire,
	 * including both address bytes (write = addr<<1, read = addr<<1 | 1).
	 * Zephyr's crc8_ccitt() is exactly that CRC. */
	const uint8_t pec_input[] = {
		mlx.addr << 1, reg, (mlx.addr << 1) | 1, rx[0], rx[1],
	};

	if (crc8_ccitt(0x00, pec_input, sizeof(pec_input)) != rx[2]) {
		LOG_DBG("reg 0x%02x: PEC mismatch", reg);
		return -EBADMSG;
	}

	uint16_t word = sys_get_le16(rx);

	if (word & ERROR_FLAG) {
		LOG_DBG("reg 0x%02x: sensor error flag", reg);
		return -ENODATA;
	}

	*out = word;
	return 0;
}

/* Datasheet: 1 count = 0.02 K. In milli-degC: raw * 20 - 273150. */
static int32_t raw_to_milli_c(uint16_t raw)
{
	return (int32_t)raw * 20 - 273150;
}

int mlx90614_read(struct mlx90614_reading *out)
{
	uint16_t obj_raw;
	uint16_t amb_raw;
	int err;

	err = read_word(REG_TOBJ1, &obj_raw);
	if (err) {
		return err;
	}
	err = read_word(REG_TA, &amb_raw);
	if (err) {
		return err;
	}

	out->obj_milli_c = raw_to_milli_c(obj_raw);
	out->amb_milli_c = raw_to_milli_c(amb_raw);
	return 0;
}
