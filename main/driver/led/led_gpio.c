/* led_gpio.c — GPIO 后端（不再直接调 ESP-IDF） */

#include "led_gpio.h"
#include "platform.h"
#include <stddef.h>

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

static void gpio_on(led_t *base)
{
    led_gpio_t *me = container_of(base, led_gpio_t, base);
    platform_gpio_set(me->pin, me->on_level);
}

static void gpio_off(led_t *base)
{
    led_gpio_t *me = container_of(base, led_gpio_t, base);
    platform_gpio_set(me->pin, me->on_level ? 0 : 1);
}

static void gpio_deinit(led_t *base)
{
    gpio_off(base);
}

static const led_ops_t s_gpio_ops = {
    .on        = gpio_on,
    .off       = gpio_off,
    .deinit    = gpio_deinit,
};

void led_gpio_init(led_gpio_t *me, const char *name, int pin, int on_level)
{
    me->base.name = name;
    me->base.ops  = &s_gpio_ops;
    me->base.state = 0;

    me->pin      = pin;
    me->on_level = on_level;

    platform_gpio_init(pin);
    platform_gpio_set(pin, on_level ? 0 : 1);
}
