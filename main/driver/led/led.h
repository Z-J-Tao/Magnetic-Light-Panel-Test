/* led.h — 统一接口
 *
 * led_t 可见（编译器需要知道大小来分配栈空间），
 * 但实际硬件操作通过 ops 表派发。
 */

#ifndef LED_H
#define LED_H

#include <stddef.h>  /* NULL, size_t */

/* ===== ops 表 ===== */
typedef struct led_ops_s led_ops_t;

/* ===== 基类 ===== */
typedef struct led_s {
    const char      *name;   /* LED 名称 */
    const led_ops_t *ops;    /* → 指向 GPIO 或 PWM 的 ops 表 */
    int state;               /* 当前状态 0/1 */
} led_t;

/* ===== ops 表定义 ===== */
struct led_ops_s {
    void (*on)(led_t *me);
    void (*off)(led_t *me);
    void (*set_brightness)(led_t *me, int level);
    void (*deinit)(led_t *me);
};

/* ===== 公共接口 ===== */
void led_on(led_t *me);
void led_off(led_t *me);
void led_set_brightness(led_t *me, int level);
void led_toggle(led_t *me);
int  led_get_state(led_t *me);
void led_deinit(led_t *me);

#endif /* LED_H */
