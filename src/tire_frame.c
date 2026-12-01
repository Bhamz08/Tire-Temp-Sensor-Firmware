/* Packs a reading into the tire temp CAN frame. No hardware access. */

#include "tire_frame.h"

#include <zephyr/sys/byteorder.h>
#include <zephyr/toolchain.h>

/* Fail the build if no corner was chosen (see Kconfig APP_CORNER). */
BUILD_ASSERT(CONFIG_APP_CORNER_INDEX >= 0,
	     "Pick a corner: add -DCONFIG_APP_CORNER_FL=y (or FR/RL/RR) to west build");

void tire_frame_pack(int32_t obj_milli_c, int32_t amb_milli_c, uint8_t status,
		     struct can_frame *frame)
{
	/* Integer division truncates toward zero; error is under one LSB. */
	int32_t obj = obj_milli_c / CONFIG_APP_OBJ_TEMP_RES_MILLI_C;
	int32_t amb = amb_milli_c / 1000 + CONFIG_APP_AMBIENT_OFFSET_C;

	/* Zero the whole struct first: flags = 0 means standard 11-bit ID,
	 * classic CAN, data frame. */
	*frame = (struct can_frame){
		.id = CONFIG_APP_CAN_BASE_ID + CONFIG_APP_CORNER_INDEX,
		.dlc = TIRE_FRAME_DLC,
	};

	/* CLAMP keeps out-of-range values at the limit instead of wrapping. */
	sys_put_le16((uint16_t)(int16_t)CLAMP(obj, INT16_MIN, INT16_MAX), &frame->data[0]);
	frame->data[2] = (uint8_t)CLAMP(amb, 0, UINT8_MAX);
	frame->data[3] = status;
}
