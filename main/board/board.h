#ifndef BOARD_H
#define BOARD_H

#include "driver/key/key.h"
#include "driver/led/led.h"
#include "driver/tx1812/tx1812.h"

/* TX1812 LED 屏幕 — 8 路数据线 GPIO */
#define TX1812_GPIO_PINS   {7, 6, 5, 4, 22, 23, 15, 3}

/* Bank 选择（SN74HC541 OE 控制） */
#define PIN_BANK_SEL_0     0
#define PIN_BANK_SEL_1     2

/* 按键 */
#define PIN_SW1            18
#define PIN_SW2            19
#define PIN_SW3            1
#define PIN_SW4            10
#define PIN_SW5            11

/* 板级初始化 */
void board_init(void);

/* TX1812 全局实例指针（board.c 定义，app 直接使用） */
extern tx1812_t *g_display;

/* 按键全局指针 */
extern key_t *g_btn_sw1;
extern key_t *g_btn_sw2;
extern key_t *g_btn_sw3;
extern key_t *g_btn_sw4;
extern key_t *g_btn_sw5;

#endif /* BOARD_H */
