/* key.c — 按键驱动（基类实现）
 *
 * 每 1ms 调用 key_tick()，内部 20ms 分频消抖。
 * 通过 key_t.ops->read() 读取硬件状态，实现与硬件解耦。
 *
 * 状态机：
 *   0: 初始状态（等待按键按下）
 *   1: 按键已按下（等待松开或长按）
 *   2: 按键已松开（等待双击或超时判定为单击）
 *   3: 双击完成（等待按键完全松开）
 *   4: 长按状态（周期性触发连发）
 */

#include "key.h"

// 按键时间参数（单位：Tick次数，假设Tick周期为1ms，则以下为毫秒数）
#define KEY_TIME_DOUBLE     100     // 双击等待时间（100ms）
#define KEY_TIME_LONG       1000    // 长按判定时间（1000ms = 1.0秒）
#define KEY_TIME_REPEAT     50      // 连发间隔时间（50ms）

/**
 * @brief 定时调用的按键状态更新函数
 * @param me 按键实例指针
 * @note 建议每1ms调用一次，这样时间参数（KEY_TIME_xxx）就对应毫秒数
 *       该函数实现了按键的消抖、单击、双击、长按、连发等事件的检测
 */
void key_tick(key_t *me)
{
    int cur;

    // 20ms 扫描分频（如果Tick周期为1ms，则这里是20ms扫描一次）
    me->cnt++;
    if (me->cnt >= 20) {
        me->cnt = 0;

        // 读取当前物理状态
        cur = me->ops->read(me);

        // === 基本事件检测 ===

        // KEY_PRESS：按键按住状态（对应旧版 KEY_HOLD）
        if (cur) {
            me->events |= KEY_PRESS;
        } else {
            me->events &= ~KEY_PRESS;
        }

        // KEY_DOWN：按键按下瞬间
        if (cur && me->prev == 0) {
            me->events |= KEY_DOWN;
        }

        // KEY_UP：按键松开瞬间
        if (cur == 0 && me->prev) {
            me->events |= KEY_UP;
        }

        // === 复杂事件状态机 ===
        // me->state 状态说明：
        // 0: 初始状态（等待按键按下）
        // 1: 按键已按下（等待松开或长按）
        // 2: 按键已松开（等待双击或超时判定为单击）
        // 3: 双击完成（等待按键完全松开）
        // 4: 长按状态（周期性触发连发）

        if (me->state == 0) {
            // 初始状态：等待按键按下
            if (cur) {
                me->timer = KEY_TIME_LONG;    // 设置长按计时
                me->state = 1;                 // 进入状态1
            }
        } else if (me->state == 1) {
            // 状态1：按键已按下，等待松开或长按
            if (cur == 0) {
                me->timer = KEY_TIME_DOUBLE;   // 设置双击等待计时
                me->state = 2;                  // 进入状态2
            } else if (me->timer == 0) {
                // 长按时间到
                me->timer = KEY_TIME_REPEAT;    // 设置连发间隔
                me->events |= KEY_LONG;         // 触发长按事件
                me->state = 4;                   // 进入连发状态
            }
        } else if (me->state == 2) {
            // 状态2：按键已松开，等待第二次按下或超时
            if (cur) {
                me->events |= KEY_DOUBLE;       // 触发双击事件
                me->state = 3;                   // 进入状态3
            } else if (me->timer == 0) {
                // 双击等待超时，判定为单击
                me->events |= KEY_SINGLE;       // 触发单击事件
                me->state = 0;                   // 回到初始状态
            }
        } else if (me->state == 3) {
            // 状态3：双击完成，等待按键完全松开
            if (cur == 0) {
                me->state = 0;                   // 回到初始状态
            }
        } else if (me->state == 4) {
            // 状态4：长按连发状态
            if (cur == 0) {
                me->state = 0;                   // 按键松开，回到初始状态
            } else if (me->timer == 0) {
                // 连发间隔时间到
                me->timer = KEY_TIME_REPEAT;     // 重置连发计时
                me->events |= KEY_REPEAT;        // 触发连发事件
                me->state = 4;                    // 保持在连发状态
            }
        }

        me->prev = cur;
    }

    // 所有按键的计时器递减（每次Tick都递减）
    if (me->timer > 0) {
        me->timer--;
    }
}

/**
 * @brief 检查指定按键的指定事件是否发生
 * @param me   按键实例指针
 * @param flag 要检查的事件标志（如 KEY_SINGLE, KEY_DOUBLE 等）
 * @return 1: 事件发生，0: 事件未发生
 *
 * @note 除了 KEY_PRESS 事件（对应旧版 KEY_HOLD），其他事件在检查后会被自动清除
 *       这样可以避免重复处理同一个事件
 */
uint8_t key_get_event(key_t *me, uint8_t flag)
{
    if (me->events & flag) {
        if (flag != KEY_PRESS) {      // KEY_PRESS 不会被清除，因为它表示持续状态
            me->events &= ~flag;       // 清除事件标志
        }
        return 1;
    }
    return 0;
}
