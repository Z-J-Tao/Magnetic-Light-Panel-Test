/* tx1812.h — TX1812 LED 矩阵驱动（基类 + ops 表）
 *
 * 仿照 driver/led 的分层结构设计：
 *   tx1812_t       — 基类，包含显存/颜色/亮度
 *   tx1812_ops_t   — 硬件操作表（update / deinit）
 *   tx1812_rmt_t   — RMT 后端（tx1812_rmt.h）
 *
 * 用法：
 *   tx1812_rmt_t display;
 *   tx1812_rmt_init(&display, "matrix", TX1812_GPIO_PINS);
 *   tx1812_show_string(&display.base, 0, 0, "Hello", TX1812_8X16);
 *   tx1812_update(&display.base);
 */

#ifndef TX1812_H
#define TX1812_H

#include <stdint.h>
#include <stddef.h>

/* ===== 显示参数 ===== */
#define TX1812_LINE         16
#define TX1812_COLUMN       16

/* 字体大小 */
#define TX1812_8X16         8
#define TX1812_6X8          6

/* 填充标志 */
#define TX1812_UNFILLED     0
#define TX1812_FILLED       1

/* ===== 颜色定义 ===== */
#define TX1812_COLOR_BLACK      0x000000
#define TX1812_COLOR_BLUE       0x0000FF
#define TX1812_COLOR_RED        0xFF0000
#define TX1812_COLOR_GREEN      0x00FF00
#define TX1812_COLOR_CYAN       0x00FFFF
#define TX1812_COLOR_MAGENTA    0xFF00FF
#define TX1812_COLOR_YELLOW     0xFFFF00
#define TX1812_COLOR_WHITE      0xFFFFFF
#define TX1812_COLOR_PURPLE     0x800080
#define TX1812_COLOR_ORANGE     0xFFA500
#define TX1812_COLOR_PINK       0xFFC0CB
#define TX1812_COLOR_GRAY       0x808080

/* ===== ops 表 ===== */
typedef struct tx1812_ops_s tx1812_ops_t;

/* ===== 基类 ===== */
typedef struct tx1812_s {
    const char          *name;              /* 名称 */
    const tx1812_ops_t  *ops;               /* → RMT 等后端 ops */

    /* 显存（8 行 × 16 列 × GRB 三字节） */
    uint8_t             display_buf[TX1812_LINE][TX1812_COLUMN][3];

    /* 颜色 & 亮度 */
    uint32_t            front_color;
    uint32_t            back_color;
    uint8_t             brightness;         /* 0 ~ 255 */
} tx1812_t;

/* ===== ops 表定义 ===== */
struct tx1812_ops_s {
    void (*update)(tx1812_t *me);
    void (*deinit)(tx1812_t *me);
};

/* ===== 公共接口 ===== */

/* 初始化 & 刷新 */
void tx1812_init(tx1812_t *me);
void tx1812_update(tx1812_t *me);

/* 显存控制 */
void tx1812_clear(tx1812_t *me);
void tx1812_clear_area(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h);
void tx1812_reverse(tx1812_t *me);
void tx1812_reverse_area(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h);
void tx1812_set_front_color(tx1812_t *me, uint32_t color);
void tx1812_set_back_color(tx1812_t *me, uint32_t color);
void tx1812_set_brightness(tx1812_t *me, uint8_t brightness);

/* 字符显示 */
void tx1812_show_char(tx1812_t *me, int16_t x, int16_t y, char ch, uint8_t font_size);
void tx1812_show_string(tx1812_t *me, int16_t x, int16_t y, const char *str, uint8_t font_size);

/* 数值显示 */
void tx1812_show_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size);
void tx1812_show_signed_num(tx1812_t *me, int16_t x, int16_t y, int32_t num, uint8_t len, uint8_t font_size);
void tx1812_show_hex_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size);
void tx1812_show_bin_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size);
void tx1812_show_float_num(tx1812_t *me, int16_t x, int16_t y, double num, uint8_t int_len, uint8_t fra_len, uint8_t font_size);

/* 图像显示 */
void tx1812_show_image(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h, const uint8_t *img);
void tx1812_printf(tx1812_t *me, int16_t x, int16_t y, uint8_t font_size, const char *fmt, ...);

/* 绘图 */
void tx1812_draw_point(tx1812_t *me, int16_t x, int16_t y);
int32_t tx1812_get_point(tx1812_t *me, int16_t x, int16_t y);
void tx1812_draw_line(tx1812_t *me, int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void tx1812_draw_rectangle(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h, uint8_t filled);
void tx1812_draw_triangle(tx1812_t *me, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t filled);
void tx1812_draw_circle(tx1812_t *me, int16_t x, int16_t y, uint16_t r, uint8_t filled);
void tx1812_draw_ellipse(tx1812_t *me, int16_t x, int16_t y, uint16_t a, uint16_t b, uint8_t filled);
void tx1812_draw_arc(tx1812_t *me, int16_t x, int16_t y, uint16_t r, int16_t start_angle, int16_t end_angle, uint8_t filled);

#endif /* TX1812_H */
