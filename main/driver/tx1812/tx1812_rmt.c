/* tx1812_rmt.c — TX1812 RMT 后端
 *
 * 利用 GPIO matrix 动态切换 RMT 输出引脚，
 * 一个通道创建一次，逐行路由，永不 delete/create。
 */

#include "tx1812_rmt.h"
#include "platform.h"
#include <stddef.h>

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

/* ===== 句柄 ===== */
static platform_rmt_channel_t *s_rmt_chan = NULL;
static platform_rmt_encoder_t *s_rmt_enc  = NULL;

/* ===== RMT 底层 ===== */

static void rmt_encoder_init(void)
{
    platform_rmt_new_byte_encoder(&s_rmt_enc,
                                  3, 8,    /* T0H = 3, T0L = 8 ticks @ 10 MHz */
                                  7, 3,    /* T1H = 7, T1L = 3 ticks */
                                  1);      /* MSB first */
}

/* ===== ops 实现 ===== */

static void rmt_update(tx1812_t *base)
{
    tx1812_rmt_t *me = container_of(base, tx1812_rmt_t, base);
    uint16_t i;
    int pins_per_bank = me->num_pins;       /* 每 bank 行数 */
    int num_banks = TX1812_LINE / pins_per_bank;

    for (int bank = 0; bank < num_banks; bank++) {
        /* 切换 Bank */
        if (bank == 0) {
            platform_gpio_set(me->bank_pin_0, 0);
            platform_gpio_set(me->bank_pin_1, 1);
        } else {
            platform_gpio_set(me->bank_pin_0, 1);
            platform_gpio_set(me->bank_pin_1, 0);
        }

        /* 发送当前 bank 的 pins_per_bank 行 */
        for (i = 0; i < (uint16_t)pins_per_bank; i++) {
            int row = bank * pins_per_bank + i;
            platform_rmt_tx_route(me->gpio_pins[i]);

            /* 亮度缩放后传输 */
            uint8_t scaled[TX1812_COLUMN * 3];
            if (base->brightness >= 255) {
                platform_rmt_transmit_bytes(s_rmt_chan, s_rmt_enc,
                                            (const uint8_t *)base->display_buf[row],
                                            TX1812_COLUMN * 3);
            } else {
                uint8_t p;
                for (p = 0; p < TX1812_COLUMN * 3; p++) {
                    scaled[p] = ((uint16_t)((uint8_t *)base->display_buf[row])[p] * base->brightness) >> 8;
                }
                platform_rmt_transmit_bytes(s_rmt_chan, s_rmt_enc,
                                            scaled, TX1812_COLUMN * 3);
            }
            platform_rmt_wait_done(s_rmt_chan);
            platform_delay_us(300);

            platform_rmt_tx_unroute(me->gpio_pins[i]);
        }
    }
}

static void rmt_deinit(tx1812_t *base)
{
    (void)base;
    platform_rmt_del_encoder(s_rmt_enc);
    s_rmt_enc = NULL;
    if (s_rmt_chan != NULL) {
        platform_rmt_channel_disable(s_rmt_chan);
        platform_rmt_del_channel(s_rmt_chan);
        s_rmt_chan = NULL;
    }
}

/* ===== ops 表 ===== */
static const tx1812_ops_t s_rmt_ops = {
    .update = rmt_update,
    .deinit = rmt_deinit,
};

/* ===== 初始化接口 ===== */

void tx1812_rmt_init(tx1812_rmt_t *me, const char *name,
                      const int *gpio_pins, int num_pins,
                      int bank_pin_0, int bank_pin_1)
{
    me->base.name = name;
    me->base.ops  = &s_rmt_ops;

    me->num_pins = num_pins;
    for (int i = 0; i < num_pins; i++)
        me->gpio_pins[i] = gpio_pins[i];

    me->bank_pin_0 = bank_pin_0;
    me->bank_pin_1 = bank_pin_1;

    /* GPIO 引脚初始化 */
    for (int i = 0; i < me->num_pins; i++) {
        platform_gpio_init(me->gpio_pins[i]);
        platform_gpio_set(me->gpio_pins[i], 0);
    }
    platform_gpio_init(me->bank_pin_0);
    platform_gpio_init(me->bank_pin_1);
    platform_gpio_set(me->bank_pin_0, 0);
    platform_gpio_set(me->bank_pin_1, 1);

    rmt_encoder_init();

    platform_rmt_new_tx_channel(&s_rmt_chan, me->gpio_pins[0],
                                10 * 1000 * 1000, 48);
    platform_rmt_channel_enable(s_rmt_chan);

    /* 基类初始化 */
    tx1812_init(&me->base);
}
