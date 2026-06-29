/* key_gpio.h — GPIO 后端 */

#ifndef KEY_GPIO_H
#define KEY_GPIO_H

#include "key.h"

typedef struct {
    key_t  base;         /* 基类 */
    int    pin;          /* GPIO 引脚号 */
    int    press_level;  /* 按下时的电平（0: 低电平按下, 1: 高电平按下） */
} key_gpio_t;

void key_gpio_init(key_gpio_t *me, const char *name, int pin, int press_level);

#endif /* KEY_GPIO_H */
