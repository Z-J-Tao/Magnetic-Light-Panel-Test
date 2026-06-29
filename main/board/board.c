#include <stdio.h>
#include "board.h"
#include "platform.h"
#include "driver/key/key_gpio.h"
#include "driver/tx1812/tx1812_rmt.h"

static key_gpio_t s_btn_sw1;
static key_gpio_t s_btn_sw2;
static key_gpio_t s_btn_sw3;
static key_gpio_t s_btn_sw4;
static key_gpio_t s_btn_sw5;

static tx1812_rmt_t s_display;
tx1812_t *g_display = &s_display.base;

key_t *g_btn_sw1 = &s_btn_sw1.base;
key_t *g_btn_sw2 = &s_btn_sw2.base;
key_t *g_btn_sw3 = &s_btn_sw3.base;
key_t *g_btn_sw4 = &s_btn_sw4.base;
key_t *g_btn_sw5 = &s_btn_sw5.base;

void board_init(void)
{
    key_gpio_init(&s_btn_sw1, "sw1", PIN_SW1, 0);
    key_gpio_init(&s_btn_sw2, "sw2", PIN_SW2, 0);
    key_gpio_init(&s_btn_sw3, "sw3", PIN_SW3, 0);
    key_gpio_init(&s_btn_sw4, "sw4", PIN_SW4, 0);
    key_gpio_init(&s_btn_sw5, "sw5", PIN_SW5, 0);

    tx1812_rmt_init(&s_display, "matrix",
                    (const int[])TX1812_GPIO_PINS, 8,
                    PIN_BANK_SEL_0, PIN_BANK_SEL_1);
}
