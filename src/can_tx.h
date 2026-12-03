#ifndef CAN_TX_H
#define CAN_TX_H

#include <zephyr/drivers/can.h>

/* Check the CAN controller is ready and start it. Returns 0 or negative errno. */
int can_tx_init(void);

/*
 * Queue a frame for sending without blocking. Returns 0, or a negative errno
 * if the frame could not be queued (e.g. -EAGAIN: all TX mailboxes still full
 * because nobody on the bus is ACKing) or if the previous frame failed.
 */
int can_tx_send(const struct can_frame *frame);

#endif
