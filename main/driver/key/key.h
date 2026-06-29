/* key.h — 按键驱动（基类 + ops 表）
 *
 * 仿照 driver/led 的分层结构：
 *   key_t       — 基类，包含事件/状态/timer
 *   key_ops_t   — 硬件操作表（read）
 *   key_gpio_t  — GPIO 后端（key_gpio.h）
 *
 * 用法：
 *   key_tick(&btn.base);  // 每 1ms 调用，内部通过 ops->read() 读硬件
 */

#ifndef KEY_H
#define KEY_H

#include <stdint.h>

/* ===== 按键事件 ===== */
#define KEY_PRESS       0x01
#define KEY_DOWN        0x02
#define KEY_UP          0x04
#define KEY_SINGLE      0x08
#define KEY_DOUBLE      0x10
#define KEY_LONG        0x20
#define KEY_REPEAT      0x40

/* ===== ops 表 ===== */
typedef struct key_ops_s key_ops_t;

/* ===== 基类 ===== */
typedef struct key_s {
    const char      *name;
    const key_ops_t *ops;
    uint8_t          events;       /* 事件标志 */
    uint8_t          state;        /* 状态机 0~4 */
    uint16_t         timer;        /* 计时器 */
    uint8_t          prev;         /* 上一次采样 */
    uint8_t          cnt;         /* 20ms 扫描计数器（内部） */
} key_t;

struct key_ops_s {
    int (*read)(key_t *me);        /* 读取硬件状态：0/1 */
};

/* ===== 公共接口 ===== */
void    key_tick(key_t *me);              /* 每 1ms 调一次 */
uint8_t key_get_event(key_t *me, uint8_t flag);

#endif /* KEY_H */
