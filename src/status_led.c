/* STATUS LED: a small thread blinks the current pattern. */

#include "status_led.h"

#include <errno.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(status_led, LOG_LEVEL_INF);

/* "led0" is the standard devicetree alias for a board's first LED. The Nucleo
 * already defines it; the custom board definition will point it at STATUS. */
#if !DT_NODE_EXISTS(DT_ALIAS(led0))
#error "Board has no led0 alias for the STATUS LED"
#endif
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

struct blink {
	int32_t on_ms;
	int32_t off_ms;
};

/* Indexed by enum status_led_pattern. */
static const struct blink patterns[] = {
	[STATUS_LED_NORMAL] = {.on_ms = 50, .off_ms = 950},
	[STATUS_LED_SENSOR_ERROR] = {.on_ms = 100, .off_ms = 100},
	[STATUS_LED_CAN_ERROR] = {.on_ms = 1000, .off_ms = 1000},
};

static atomic_t current = ATOMIC_INIT(STATUS_LED_NORMAL);

#define LED_STACK_SIZE 512
#define LED_PRIORITY   7 /* lower priority (bigger number) than main */
K_THREAD_STACK_DEFINE(led_stack, LED_STACK_SIZE);
static struct k_thread led_thread;

static void led_loop(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	while (true) {
		const struct blink *b = &patterns[atomic_get(&current)];

		/* Pin was configured in status_led_init, so these can't fail
		 * in a way we could act on; return values ignored. */
		gpio_pin_set_dt(&led, 1);
		k_msleep(b->on_ms);
		gpio_pin_set_dt(&led, 0);
		k_msleep(b->off_ms);
	}
}

int status_led_init(void)
{
	if (!gpio_is_ready_dt(&led)) {
		LOG_ERR("LED GPIO port %s not ready", led.port->name);
		return -ENODEV;
	}

	int err = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

	if (err) {
		LOG_ERR("LED pin configure failed (%d)", err);
		return err;
	}

	k_thread_create(&led_thread, led_stack, K_THREAD_STACK_SIZEOF(led_stack), led_loop,
			NULL, NULL, NULL, LED_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&led_thread, "status_led");
	return 0;
}

void status_led_set(enum status_led_pattern pattern)
{
	atomic_set(&current, pattern);
}
