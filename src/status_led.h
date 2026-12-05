#ifndef STATUS_LED_H
#define STATUS_LED_H

enum status_led_pattern {
	STATUS_LED_NORMAL,       /* short blip once a second (heartbeat) */
	STATUS_LED_SENSOR_ERROR, /* fast blink, 5 Hz */
	STATUS_LED_CAN_ERROR,    /* slow blink, 1 s on / 1 s off */
};

/* Configure the LED pin and start the blink thread. Returns 0 or negative errno. */
int status_led_init(void);

/* Switch pattern; takes effect at the next blink. Safe from any thread. */
void status_led_set(enum status_led_pattern pattern);

#endif
