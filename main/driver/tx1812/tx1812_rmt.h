/* tx1812_rmt.h — TX1812 RMT 后端 */

#ifndef TX1812_RMT_H
#define TX1812_RMT_H

#include "tx1812.h"

/* RMT 后端结构体：第一个字段是 tx1812_t（基类） */
typedef struct {
    tx1812_t    base;                       /* 基类（显存/颜色/ops） */
    int         gpio_pins[TX1812_LINE];     /* 数据线引脚表 */
    int         num_pins;                   /* 数据线数量（= 每 bank 行数） */
    int         bank_pin_0;                 /* Bank 选择位 0 */
    int         bank_pin_1;                 /* Bank 选择位 1 */
} tx1812_rmt_t;

void tx1812_rmt_init(tx1812_rmt_t *me, const char *name,
                      const int *gpio_pins, int num_pins,
                      int bank_pin_0, int bank_pin_1);

#endif /* TX1812_RMT_H */
