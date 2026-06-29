/* key_gpio.c — GPIO 按键后端 */

#include "key_gpio.h"
#include "platform.h"
#include <stddef.h>

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

static int gpio_read(key_t *base)
{
    key_gpio_t *me = container_of(base, key_gpio_t, base);
    return platform_gpio_read(me->pin) == me->press_level;
}

static const key_ops_t s_gpio_ops = {
    .read = gpio_read,
};

void key_gpio_init(key_gpio_t *me, const char *name, int pin, int press_level)
{
    me->base.name  = name;
    me->base.ops   = &s_gpio_ops;
    me->base.events = 0;
    me->base.state  = 0;
    me->base.timer  = 0;
    me->base.prev   = 0;
    me->base.cnt   = 0;

    me->pin         = pin;
    me->press_level = press_level;

    platform_gpio_init_input(pin);
}
