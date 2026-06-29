/* led_gpio.h — GPIO 后端 */

#ifndef LED_GPIO_H
#define LED_GPIO_H

#include "led.h"

/* GPIO 结构体：第一个字段是 led_t（基类） */
typedef struct {
    led_t  base;         /* 基类（ops + state） */
    int    pin;          /* GPIO 引脚号 */
    int    on_level;     /* 有效电平 */
} led_gpio_t;

void led_gpio_init(led_gpio_t *me, const char *name, int pin, int on_level);

#endif /* LED_GPIO_H */
