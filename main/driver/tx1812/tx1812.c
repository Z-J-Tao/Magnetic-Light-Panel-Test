/* tx1812.c — ops 派发 + 绘图函数 */

#include "tx1812.h"
#include "tx1812_font.h"
#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>

/* ==================================================================
 *  ops 派发
 * ================================================================*/

void tx1812_init(tx1812_t *me)
{
    assert(me != NULL);
    assert(me->ops != NULL);

    me->front_color = TX1812_COLOR_WHITE;
    me->back_color  = TX1812_COLOR_BLACK;
    me->brightness  = 64;     /* ~25 % */

    tx1812_clear(me);
    tx1812_update(me);
}

void tx1812_update(tx1812_t *me)
{
    assert(me != NULL);
    assert(me->ops != NULL);
    assert(me->ops->update != NULL);

    me->ops->update(me);
}

/* ==================================================================
 *  显存控制
 * ================================================================*/

void tx1812_clear(tx1812_t *me)
{
    uint16_t x, y;
    for (y = 0; y < TX1812_LINE; y++) {
        for (x = 0; x < TX1812_COLUMN; x++) {
            me->display_buf[y][x][0] = (me->back_color >>  8) & 0xFF;  /* G */
            me->display_buf[y][x][1] = (me->back_color >> 16) & 0xFF;  /* R */
            me->display_buf[y][x][2] =  me->back_color        & 0xFF;  /* B */
        }
    }
}

void tx1812_clear_area(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h)
{
    uint16_t i, j;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) {
            me->display_buf[j][i][0] = (me->back_color >>  8) & 0xFF;
            me->display_buf[j][i][1] = (me->back_color >> 16) & 0xFF;
            me->display_buf[j][i][2] =  me->back_color        & 0xFF;
        }
    }
}

void tx1812_reverse(tx1812_t *me)
{
    uint16_t x, y;
    for (y = 0; y < TX1812_LINE; y++) {
        for (x = 0; x < TX1812_COLUMN; x++) {
            me->display_buf[y][x][0] = ~me->display_buf[y][x][0];
            me->display_buf[y][x][1] = ~me->display_buf[y][x][1];
            me->display_buf[y][x][2] = ~me->display_buf[y][x][2];
        }
    }
}

void tx1812_reverse_area(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h)
{
    uint16_t i, j;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) {
            me->display_buf[j][i][0] = ~me->display_buf[j][i][0];
            me->display_buf[j][i][1] = ~me->display_buf[j][i][1];
            me->display_buf[j][i][2] = ~me->display_buf[j][i][2];
        }
    }
}

void tx1812_set_front_color(tx1812_t *me, uint32_t color)
{
    me->front_color = color;
}

void tx1812_set_back_color(tx1812_t *me, uint32_t color)
{
    me->back_color = color;
}

void tx1812_set_brightness(tx1812_t *me, uint8_t brightness)
{
    /* 亮度最大限死 10%（值 = 25），请勿修改此上限 */
    if (brightness > 25) brightness = 25;
    me->brightness = brightness;
}

/* ==================================================================
 *  显存写入
 * ================================================================*/

void tx1812_write_datas(tx1812_t *me,
                         int32_t x0, int32_t x1,
                         int32_t y0, int32_t y1,
                         const uint8_t *datas)
{
    int i, j;
    for (i = y0; i <= y1; i++) {
        for (j = x0; j <= x1; j++) {
            uint32_t idx = ((i - y0) * (x1 - x0 + 1) + (j - x0)) * 3;
            me->display_buf[i][j][0] = datas[idx + 1];   /* G */
            me->display_buf[i][j][1] = datas[idx + 0];   /* R */
            me->display_buf[i][j][2] = datas[idx + 2];   /* B */
        }
    }
}

/* ==================================================================
 *  工具函数（内部）
 * ================================================================*/

static uint32_t u32_pow(uint32_t x, uint32_t y)
{
    uint32_t r = 1;
    while (y--) r *= x;
    return r;
}

static uint8_t pnpoly(uint8_t nvert, const int16_t *vertx, const int16_t *verty,
                       int16_t testx, int16_t testy)
{
    int16_t i, j, c = 0;
    for (i = 0, j = nvert - 1; i < nvert; j = i++) {
        if (((verty[i] > testy) != (verty[j] > testy)) &&
            (testx < (int32_t)(vertx[j] - vertx[i]) * (testy - verty[i]) / (verty[j] - verty[i]) + vertx[i]))
        {
            c = !c;
        }
    }
    return c;
}

static uint8_t is_in_angle(int16_t x, int16_t y, int16_t start, int16_t end)
{
    int16_t angle = (int16_t)(atan2(y, x) / 3.14159265 * 180);
    if (start < end)
        return (angle >= start && angle <= end);
    else
        return (angle >= start || angle <= end);
}

/* ==================================================================
 *  字符 / 字符串显示
 * ================================================================*/

void tx1812_show_char(tx1812_t *me, int16_t x, int16_t y, char ch, uint8_t font_size)
{
    if (font_size == TX1812_8X16)
        tx1812_show_image(me, x, y, 8, 16, TX1812_F8x16[ch - ' ']);
    else if (font_size == TX1812_6X8)
        tx1812_show_image(me, x, y, 6, 8, TX1812_F6x8[ch - ' ']);
}

void tx1812_show_string(tx1812_t *me, int16_t x, int16_t y, const char *str, uint8_t font_size)
{
    uint16_t i = 0;
    uint16_t x_off = 0;

    while (str[i] != '\0') {
        char single[5];
        uint8_t clen = 0;

#ifdef TX1812_CHARSET_UTF8
        uint8_t b = (uint8_t)str[i];
        if ((b & 0x80) == 0x00) { clen = 1; single[0] = str[i++]; }
        else if ((b & 0xE0) == 0xC0) { clen = 2; single[0] = str[i++]; if (!str[i]) break; single[1] = str[i++]; }
        else if ((b & 0xF0) == 0xE0) { clen = 3; single[0] = str[i++]; if (!str[i]) break; single[1] = str[i++]; if (!str[i]) break; single[2] = str[i++]; }
        else if ((b & 0xF8) == 0xF0) { clen = 4; single[0] = str[i++]; if (!str[i]) break; single[1] = str[i++]; if (!str[i]) break; single[2] = str[i++]; if (!str[i]) break; single[3] = str[i++]; }
        else { i++; continue; }
        single[clen] = '\0';
#endif

#ifdef TX1812_CHARSET_GB2312
        if (((uint8_t)str[i] & 0x80) == 0) { clen = 1; single[0] = str[i++]; }
        else { clen = 2; single[0] = str[i++]; if (!str[i]) break; single[1] = str[i++]; }
        single[clen] = '\0';
#endif

        if (clen == 1) {
            tx1812_show_char(me, x + x_off, y, single[0], font_size);
            x_off += font_size;
        } else {
            uint16_t p;
            for (p = 0; strcmp(TX1812_CF16x16[p].Index, "") != 0; p++) {
                if (strcmp(TX1812_CF16x16[p].Index, single) == 0) break;
            }
            if (font_size == TX1812_8X16) {
                tx1812_show_image(me, x + x_off, y, 16, 16, TX1812_CF16x16[p].Data);
                x_off += 16;
            } else {
                tx1812_show_char(me, x + x_off, y, '?', TX1812_6X8);
                x_off += TX1812_6X8;
            }
        }
    }
}

/* ==================================================================
 *  数值显示
 * ================================================================*/

void tx1812_show_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size)
{
    uint8_t i;
    for (i = 0; i < len; i++)
        tx1812_show_char(me, x + i * font_size, y,
                         num / u32_pow(10, len - i - 1) % 10 + '0', font_size);
}

void tx1812_show_signed_num(tx1812_t *me, int16_t x, int16_t y, int32_t num, uint8_t len, uint8_t font_size)
{
    uint8_t i;
    uint32_t n;
    if (num >= 0) {
        tx1812_show_char(me, x, y, '+', font_size);
        n = num;
    } else {
        tx1812_show_char(me, x, y, '-', font_size);
        n = -num;
    }
    for (i = 0; i < len; i++)
        tx1812_show_char(me, x + (i + 1) * font_size, y,
                         n / u32_pow(10, len - i - 1) % 10 + '0', font_size);
}

void tx1812_show_hex_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size)
{
    uint8_t i, s;
    for (i = 0; i < len; i++) {
        s = num / u32_pow(16, len - i - 1) % 16;
        if (s < 10)
            tx1812_show_char(me, x + i * font_size, y, s + '0', font_size);
        else
            tx1812_show_char(me, x + i * font_size, y, s - 10 + 'A', font_size);
    }
}

void tx1812_show_bin_num(tx1812_t *me, int16_t x, int16_t y, uint32_t num, uint8_t len, uint8_t font_size)
{
    uint8_t i;
    for (i = 0; i < len; i++)
        tx1812_show_char(me, x + i * font_size, y,
                         num / u32_pow(2, len - i - 1) % 2 + '0', font_size);
}

void tx1812_show_float_num(tx1812_t *me, int16_t x, int16_t y, double num, uint8_t int_len, uint8_t fra_len, uint8_t font_size)
{
    uint32_t pow_n, int_n, fra_n;

    if (num >= 0)
        tx1812_show_char(me, x, y, '+', font_size);
    else {
        tx1812_show_char(me, x, y, '-', font_size);
        num = -num;
    }

    int_n  = (uint32_t)num;
    num   -= int_n;
    pow_n  = u32_pow(10, fra_len);
    fra_n  = (uint32_t)round(num * pow_n);
    int_n += fra_n / pow_n;

    tx1812_show_num(me, x + font_size, y, int_n, int_len, font_size);
    tx1812_show_char(me, x + (int_len + 1) * font_size, y, '.', font_size);
    tx1812_show_num(me, x + (int_len + 2) * font_size, y, fra_n, fra_len, font_size);
}

void tx1812_printf(tx1812_t *me, int16_t x, int16_t y, uint8_t font_size, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    tx1812_show_string(me, x, y, buf, font_size);
}

/* ==================================================================
 *  图像显示
 * ================================================================*/

void tx1812_show_image(tx1812_t *me, int16_t x, int16_t y,
                        uint16_t w, uint16_t h, const uint8_t *img)
{
    uint16_t i, j, k;
    for (j = 0; j < h; j += 8) {
        for (i = 0; i < w; i++) {
            uint8_t byte = img[(j / 8) * w + i];
            for (k = 0; k < 8; k++) {
                if (byte & (1 << k)) {
                    me->display_buf[y + j + k][x + i][0] = (me->front_color >>  8) & 0xFF;
                    me->display_buf[y + j + k][x + i][1] = (me->front_color >> 16) & 0xFF;
                    me->display_buf[y + j + k][x + i][2] =  me->front_color        & 0xFF;
                }
            }
        }
    }
}

/* ==================================================================
 *  绘图
 * ================================================================*/

void tx1812_draw_point(tx1812_t *me, int16_t x, int16_t y)
{
    if (x >= 0 && x < TX1812_COLUMN && y >= 0 && y < TX1812_LINE) {
        me->display_buf[y][x][0] = (me->front_color >>  8) & 0xFF;
        me->display_buf[y][x][1] = (me->front_color >> 16) & 0xFF;
        me->display_buf[y][x][2] =  me->front_color        & 0xFF;
    }
}

int32_t tx1812_get_point(tx1812_t *me, int16_t x, int16_t y)
{
    if (x >= 0 && x < TX1812_COLUMN && y >= 0 && y < TX1812_LINE) {
        uint8_t g = me->display_buf[y][x][0];
        uint8_t r = me->display_buf[y][x][1];
        uint8_t b = me->display_buf[y][x][2];
        return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    return -1;
}

void tx1812_draw_line(tx1812_t *me, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t x, y, dx, dy, d, incrE, incrNE, temp;
    int16_t sx = x0, sy = y0, ex = x1, ey = y1;
    uint8_t yflag = 0, xyflag = 0;

    if (sy == ey) {
        if (sx > ex) { temp = sx; sx = ex; ex = temp; }
        for (x = sx; x <= ex; x++) tx1812_draw_point(me, x, sy);
        return;
    }
    if (sx == ex) {
        if (sy > ey) { temp = sy; sy = ey; ey = temp; }
        for (y = sy; y <= ey; y++) tx1812_draw_point(me, sx, y);
        return;
    }

    if (sx > ex) {
        temp = sx; sx = ex; ex = temp;
        temp = sy; sy = ey; ey = temp;
    }
    if (sy > ey) {
        sy = -sy; ey = -ey;
        yflag = 1;
    }
    if (ey - sy > ex - sx) {
        temp = sx; sx = sy; sy = temp;
        temp = ex; ex = ey; ey = temp;
        xyflag = 1;
    }

    dx = ex - sx;
    dy = ey - sy;
    incrE  = 2 * dy;
    incrNE = 2 * (dy - dx);
    d = 2 * dy - dx;
    x = sx; y = sy;

    if (yflag && xyflag)      tx1812_draw_point(me, y, -x);
    else if (yflag)           tx1812_draw_point(me, x, -y);
    else if (xyflag)          tx1812_draw_point(me, y, x);
    else                      tx1812_draw_point(me, x, y);

    while (x < ex) {
        x++;
        if (d < 0) d += incrE;
        else { y++; d += incrNE; }

        if (yflag && xyflag)      tx1812_draw_point(me, y, -x);
        else if (yflag)           tx1812_draw_point(me, x, -y);
        else if (xyflag)          tx1812_draw_point(me, y, x);
        else                      tx1812_draw_point(me, x, y);
    }
}

void tx1812_draw_rectangle(tx1812_t *me, int16_t x, int16_t y, uint16_t w, uint16_t h, uint8_t filled)
{
    int16_t i, j;
    if (!filled) {
        for (i = x; i < x + w; i++) {
            tx1812_draw_point(me, i, y);
            tx1812_draw_point(me, i, y + h - 1);
        }
        for (i = y; i < y + h; i++) {
            tx1812_draw_point(me, x, i);
            tx1812_draw_point(me, x + w - 1, i);
        }
    } else {
        for (i = x; i < x + w; i++)
            for (j = y; j < y + h; j++)
                tx1812_draw_point(me, i, j);
    }
}

void tx1812_draw_triangle(tx1812_t *me,
                           int16_t x0, int16_t y0,
                           int16_t x1, int16_t y1,
                           int16_t x2, int16_t y2,
                           uint8_t filled)
{
    if (!filled) {
        tx1812_draw_line(me, x0, y0, x1, y1);
        tx1812_draw_line(me, x0, y0, x2, y2);
        tx1812_draw_line(me, x1, y1, x2, y2);
    } else {
        int16_t minx = x0, miny = y0, maxx = x0, maxy = y0;
        int16_t i, j;
        int16_t vx[] = {x0, x1, x2};
        int16_t vy[] = {y0, y1, y2};

        if (x1 < minx) minx = x1;
        if (x2 < minx) minx = x2;
        if (y1 < miny) miny = y1;
        if (y2 < miny) miny = y2;
        if (x1 > maxx) maxx = x1;
        if (x2 > maxx) maxx = x2;
        if (y1 > maxy) maxy = y1;
        if (y2 > maxy) maxy = y2;

        for (i = minx; i <= maxx; i++)
            for (j = miny; j <= maxy; j++)
                if (pnpoly(3, vx, vy, i, j))
                    tx1812_draw_point(me, i, j);
    }
}

void tx1812_draw_circle(tx1812_t *me, int16_t x, int16_t y, uint16_t r, uint8_t filled)
{
    int16_t cx = 0, cy = r, d = 1 - r, j;

    /* 起始点 */
    tx1812_draw_point(me, x + cx, y + cy);
    tx1812_draw_point(me, x - cx, y - cy);
    tx1812_draw_point(me, x + cy, y + cx);
    tx1812_draw_point(me, x - cy, y - cx);
    if (filled) {
        for (j = -cy; j < cy; j++) tx1812_draw_point(me, x, y + j);
    }

    while (cx < cy) {
        cx++;
        if (d < 0) d += 2 * cx + 1;
        else { cy--; d += 2 * (cx - cy) + 1; }

        tx1812_draw_point(me, x + cx, y + cy);
        tx1812_draw_point(me, x + cy, y + cx);
        tx1812_draw_point(me, x - cx, y - cy);
        tx1812_draw_point(me, x - cy, y - cx);
        tx1812_draw_point(me, x + cx, y - cy);
        tx1812_draw_point(me, x + cy, y - cx);
        tx1812_draw_point(me, x - cx, y + cy);
        tx1812_draw_point(me, x - cy, y + cx);

        if (filled) {
            for (j = -cy; j < cy; j++) {
                tx1812_draw_point(me, x + cx, y + j);
                tx1812_draw_point(me, x - cx, y + j);
            }
            for (j = -cx; j < cx; j++) {
                tx1812_draw_point(me, x - cy, y + j);
                tx1812_draw_point(me, x + cy, y + j);
            }
        }
    }
}

void tx1812_draw_ellipse(tx1812_t *me, int16_t x, int16_t y, uint16_t a, uint16_t b, uint8_t filled)
{
    int16_t cx = 0, cy = b, j;
    float d1, d2;

    if (filled) {
        for (j = -cy; j < cy; j++) tx1812_draw_point(me, x, y + j);
    }
    tx1812_draw_point(me, x + cx, y + cy);
    tx1812_draw_point(me, x - cx, y - cy);
    tx1812_draw_point(me, x - cx, y + cy);
    tx1812_draw_point(me, x + cx, y - cy);

    d1 = (float)b * b + (float)a * a * (-b + 0.5f);

    while ((int32_t)b * b * (cx + 1) < (int32_t)a * a * (cy - 0.5f)) {
        if (d1 <= 0) d1 += b * b * (2 * cx + 3);
        else { d1 += b * b * (2 * cx + 3) + a * a * (-2 * cy + 2); cy--; }
        cx++;

        if (filled) {
            for (j = -cy; j < cy; j++) {
                tx1812_draw_point(me, x + cx, y + j);
                tx1812_draw_point(me, x - cx, y + j);
            }
        }
        tx1812_draw_point(me, x + cx, y + cy);
        tx1812_draw_point(me, x - cx, y - cy);
        tx1812_draw_point(me, x - cx, y + cy);
        tx1812_draw_point(me, x + cx, y - cy);
    }

    d2 = (float)b * b * (cx + 0.5f) * (cx + 0.5f) + (float)a * a * (cy - 1) * (cy - 1) - (float)a * a * b * b;

    while (cy > 0) {
        if (d2 <= 0) { d2 += b * b * (2 * cx + 2) + a * a * (-2 * cy + 3); cx++; }
        else d2 += a * a * (-2 * cy + 3);
        cy--;

        if (filled) {
            for (j = -cy; j < cy; j++) {
                tx1812_draw_point(me, x + cx, y + j);
                tx1812_draw_point(me, x - cx, y + j);
            }
        }
        tx1812_draw_point(me, x + cx, y + cy);
        tx1812_draw_point(me, x - cx, y - cy);
        tx1812_draw_point(me, x - cx, y + cy);
        tx1812_draw_point(me, x + cx, y - cy);
    }
}

void tx1812_draw_arc(tx1812_t *me, int16_t x, int16_t y, uint16_t r,
                      int16_t start_angle, int16_t end_angle, uint8_t filled)
{
    int16_t cx = 0, cy = r, d = 1 - r, j;

    if (is_in_angle(cx, cy, start_angle, end_angle)) tx1812_draw_point(me, x + cx, y + cy);
    if (is_in_angle(-cx, -cy, start_angle, end_angle)) tx1812_draw_point(me, x - cx, y - cy);
    if (is_in_angle(cy, cx, start_angle, end_angle)) tx1812_draw_point(me, x + cy, y + cx);
    if (is_in_angle(-cy, -cx, start_angle, end_angle)) tx1812_draw_point(me, x - cy, y - cx);

    if (filled) {
        for (j = -cy; j < cy; j++)
            if (is_in_angle(0, j, start_angle, end_angle))
                tx1812_draw_point(me, x, y + j);
    }

    while (cx < cy) {
        cx++;
        if (d < 0) d += 2 * cx + 1;
        else { cy--; d += 2 * (cx - cy) + 1; }

        if (is_in_angle(cx, cy, start_angle, end_angle)) tx1812_draw_point(me, x + cx, y + cy);
        if (is_in_angle(cy, cx, start_angle, end_angle)) tx1812_draw_point(me, x + cy, y + cx);
        if (is_in_angle(-cx, -cy, start_angle, end_angle)) tx1812_draw_point(me, x - cx, y - cy);
        if (is_in_angle(-cy, -cx, start_angle, end_angle)) tx1812_draw_point(me, x - cy, y - cx);
        if (is_in_angle(cx, -cy, start_angle, end_angle)) tx1812_draw_point(me, x + cx, y - cy);
        if (is_in_angle(cy, -cx, start_angle, end_angle)) tx1812_draw_point(me, x + cy, y - cx);
        if (is_in_angle(-cx, cy, start_angle, end_angle)) tx1812_draw_point(me, x - cx, y + cy);
        if (is_in_angle(-cy, cx, start_angle, end_angle)) tx1812_draw_point(me, x - cy, y + cx);

        if (filled) {
            for (j = -cy; j < cy; j++) {
                if (is_in_angle(cx, j, start_angle, end_angle)) tx1812_draw_point(me, x + cx, y + j);
                if (is_in_angle(-cx, j, start_angle, end_angle)) tx1812_draw_point(me, x - cx, y + j);
            }
            for (j = -cx; j < cx; j++) {
                if (is_in_angle(-cy, j, start_angle, end_angle)) tx1812_draw_point(me, x - cy, y + j);
                if (is_in_angle(cy, j, start_angle, end_angle)) tx1812_draw_point(me, x + cy, y + j);
            }
        }
    }
}
