/* led_pwm.c — PWM 后端（不再直接调 ESP-IDF） */

#include "led_pwm.h"
#include "platform.h"
#include <stddef.h>

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

static void pwm_on(led_t *base)
{
    led_pwm_t *me = container_of(base, led_pwm_t, base);
    platform_pwm_set_duty(me->channel_idx, 1023);
    platform_pwm_update(me->channel_idx);
}

static void pwm_off(led_t *base)
{
    led_pwm_t *me = container_of(base, led_pwm_t, base);
    platform_pwm_set_duty(me->channel_idx, 0);
    platform_pwm_update(me->channel_idx);
}

static void pwm_set(led_t *base, int level)
{
    led_pwm_t *me = container_of(base, led_pwm_t, base);
    uint32_t duty = (level * 1023) / 100;
    platform_pwm_set_duty(me->channel_idx, duty);
    platform_pwm_update(me->channel_idx);
}

static void pwm_deinit(led_t *base)
{
    pwm_off(base);
}

static const led_ops_t s_pwm_ops = {
    .on             = pwm_on,
    .off            = pwm_off,
    .set_brightness = pwm_set,
    .deinit         = pwm_deinit,
};

void led_pwm_init(led_pwm_t *me, const char *name, int gpio_num, int channel_idx)
{
    me->base.name = name;
    me->base.ops  = &s_pwm_ops;
    me->base.state = 0;

    me->gpio_num    = gpio_num;
    me->channel_idx = channel_idx;

    platform_pwm_init(gpio_num, 0, channel_idx);
}
