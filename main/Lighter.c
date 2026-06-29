/* Lighter.c — 上电点亮 16×16 灯珠屏（白色） */

#include "board.h"

void app_main(void)
{
    board_init();
    tx1812_set_brightness(g_display, 25);

    /* 全屏点亮白色 */
    tx1812_set_front_color(g_display, TX1812_COLOR_WHITE);
    for (int y = 0; y < TX1812_LINE; y++)
        for (int x = 0; x < TX1812_COLUMN; x++)
            tx1812_draw_point(g_display, x, y);

    tx1812_update(g_display);

    /* 保持常亮 */
    while (1);
}
