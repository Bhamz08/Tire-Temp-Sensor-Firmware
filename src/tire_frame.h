#ifndef TIRE_FRAME_H
#define TIRE_FRAME_H

#include <stdint.h>
#include <zephyr/drivers/can.h>
#include <zephyr/sys/util.h>

/*
 * CAN frame layout. UNCONFIRMED: agree this with whoever writes the logger /
 * dash code. Scale and offset values are in the app Kconfig.
 *
 *   byte 0-1  object temp, int16 little-endian, CONFIG_APP_OBJ_TEMP_RES_MILLI_C per bit
 *   byte 2    ambient temp, uint8, degC + CONFIG_APP_AMBIENT_OFFSET_C
 *   byte 3    status bits (below)
 *
 * When a sensor bit is set, the temperature bytes are 0 and not valid.
 */
#define TIRE_FRAME_DLC 4

#define TIRE_STATUS_SENSOR_ERROR BIT(0) /* I2C failure or sensor error flag */
#define TIRE_STATUS_PEC_MISMATCH BIT(1) /* checksum failed */
#define TIRE_STATUS_OVERTEMP     BIT(2) /* object > CONFIG_APP_OVERTEMP_C */

/* Fill *frame with this board's ID and the encoded values. Pure function:
 * touches no hardware. */
void tire_frame_pack(int32_t obj_milli_c, int32_t amb_milli_c, uint8_t status,
		     struct can_frame *frame);

#endif
