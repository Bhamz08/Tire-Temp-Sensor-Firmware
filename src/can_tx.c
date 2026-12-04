/* CAN controller setup and frame sending. */

#include "can_tx.h"

#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(can_tx, LOG_LEVEL_INF);

/* The controller chosen as zephyr,canbus in the board overlay. Its bitrate
 * comes from the devicetree and is applied when the driver initialises. */
static const struct device *const can_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));

/* Result of the most recent completed send, written from interrupt context
 * by tx_done(). atomic_t makes the read/write safe across contexts. */
static atomic_t last_tx_error = ATOMIC_INIT(0);

/* Runs in interrupt context when the controller finishes (or gives up on) a
 * frame. Keep it tiny. */
static void tx_done(const struct device *dev, int error, void *user_data)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(user_data);
	atomic_set(&last_tx_error, error);
}

int can_tx_init(void)
{
	if (!device_is_ready(can_dev)) {
		LOG_ERR("CAN device %s not ready", can_dev->name);
		return -ENODEV;
	}

	/* Since Zephyr 3.3 the controller starts stopped; nothing is sent
	 * until can_start(). */
	int err = can_start(can_dev);

	if (err) {
		LOG_ERR("can_start failed (%d)", err);
		return err;
	}
	return 0;
}

int can_tx_send(const struct can_frame *frame)
{
	/* K_NO_WAIT + a callback = don't block the main loop. If nobody ACKs,
	 * the controller keeps retrying in hardware, the mailboxes fill up and
	 * this call returns -EAGAIN, which we report as a CAN error. */
	int err = can_send(can_dev, frame, K_NO_WAIT, tx_done, NULL);

	if (err) {
		return err;
	}
	return (int)atomic_get(&last_tx_error);
}
