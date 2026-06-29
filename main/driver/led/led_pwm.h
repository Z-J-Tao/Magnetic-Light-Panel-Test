/* led_pwm.h — PWM 后端 */

#ifndef LED_PWM_H
#define LED_PWM_H

#include "led.h"

typedef struct {
    led_t  base;         /* 基类 */
    int    gpio_num;
    int    channel_idx;
} led_pwm_t;

void led_pwm_init(led_pwm_t *me, const char *name, int gpio_num, int channel_idx);

#endif /* LED_PWM_H */
