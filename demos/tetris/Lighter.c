/* Lighter.c — 俄罗斯方块（左边缘为地面，方块从右向左落下） */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "board.h"
#include "driver/key/key_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define GAME_H     31           /* 游戏区宽度（不含地面列） */
#define GAME_W     16           /* 游戏区宽度（像素，y 方向） */
#define Y_OFF      ((16 - GAME_W) / 2)  /* 垂直居中 */

#define BTN_LEFT   PIN_SW1      /* ↓ 左移（y 减） */
#define BTN_RIGHT  PIN_SW2      /* ↓ 右移（y 加） */
#define BTN_ROT    PIN_SW3      /* ↻ 旋转 */
#define BTN_DOWN   PIN_SW4      /* ← 加速左移 */
#define BTN_DROP   PIN_SW5      /* ⬇ 直接落到底 */

/* 方块形状 */
static const uint8_t SHAPES[7][16] = {
    {1,1,1,1, 0,0,0,0, 0,0,0,0, 0,0,0,0}, /* I */
    {1,1,1,0, 0,1,0,0, 0,0,0,0, 0,0,0,0}, /* T */
    {1,1,0,0, 1,1,0,0, 0,0,0,0, 0,0,0,0}, /* O */
    {0,1,1,0, 1,1,0,0, 0,0,0,0, 0,0,0,0}, /* S */
    {1,1,0,0, 0,1,1,0, 0,0,0,0, 0,0,0,0}, /* Z */
    {1,1,1,0, 1,0,0,0, 0,0,0,0, 0,0,0,0}, /* L */
    {1,1,1,0, 0,0,1,0, 0,0,0,0, 0,0,0,0}, /* J */
};
static const uint32_t COLORS[7] = { 0x00FFFF,0xFF00FF,0xFFFF00,0x00FF00,0xFF0000,0xFFA500,0x0000FF };

static uint8_t board[GAME_H][GAME_W];
static int cur, cr, cc, rot, score, gameover;
static key_gpio_t k_left, k_right, k_rot, k_down, k_drop;

/* ---- 旋转 ---- */
static void rot_shape(const uint8_t *s, uint8_t *d)
{
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            d[c * 4 + (3 - r)] = s[r * 4 + c];
}

/* ---- 碰撞：方块能否放在 (row, col) 位置 ---- */
static int coll(int t, int row, int col, int rv)
{
    uint8_t s[16]; memcpy(s, SHAPES[t], 16);
    for (int i = 0; i < rv; i++) { uint8_t t[16]; memcpy(t, s, 16); rot_shape(t, s); }
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (s[r*4+c]) {
                int dr = row + r, dc = col + c;
                if (dr < 0 || dr >= GAME_H || dc < 0 || dc >= GAME_W) return 1;
                if (board[dr][dc]) return 1;
            }
    return 0;
}

/* ---- 锁定到 board ---- */
static void lock(void)
{
    uint8_t s[16]; memcpy(s, SHAPES[cur], 16);
    for (int i = 0; i < rot; i++) { uint8_t t[16]; memcpy(t, s, 16); rot_shape(t, s); }
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (s[r*4+c]) { int d = cr + r, y = cc + c; if (d >= 0 && d < GAME_H && y >= 0 && y < GAME_W) board[d][y] = cur + 1; }
    /* 消列：满列（10 个）移除 */
    for (int d = 0; d < GAME_H; d++) {
        int full = 1;
        for (int y = 0; y < GAME_W; y++) if (!board[d][y]) { full = 0; break; }
        if (full) {
            memmove(board[1], board[0], d * sizeof(board[0]));
            memset(board[0], 0, GAME_W);
            score += 10;
        }
    }
}

static void spawn(void)
{
    cur = rand() % 7; cr = GAME_H - 4; cc = GAME_W / 2 - 2; rot = 0;
    if (coll(cur, cr, cc, rot)) gameover = 1;
}

/* ---- 渲染 ---- */
static void render(void)
{
    tx1812_clear(g_display);

    /* 地面标记（左边界 = 灰，右边界 = 灰） */
    tx1812_set_front_color(g_display, 0x808080);
    for (int y = 0; y < 16; y++) {
        tx1812_draw_point(g_display, 0, y);
        tx1812_draw_point(g_display, 31, y);
    }

    /* board（重力向左：board[d][y] → screen (1+d, Y_OFF+y) ） */
    for (int d = 0; d < GAME_H; d++)
        for (int y = 0; y < GAME_W; y++)
            if (board[d][y]) {
                tx1812_set_front_color(g_display, COLORS[board[d][y]-1]);
                tx1812_draw_point(g_display, 1 + d, Y_OFF + y);
            }

    /* 当前方块 */
    if (!gameover) {
        uint8_t s[16]; memcpy(s, SHAPES[cur], 16);
        for (int i = 0; i < rot; i++) { uint8_t t[16]; memcpy(t, s, 16); rot_shape(t, s); }
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                if (s[r*4+c]) {
                    int sx = 1 + cr + r, sy = Y_OFF + cc + c;
                    tx1812_set_front_color(g_display, COLORS[cur]);
                    tx1812_draw_point(g_display, sx, sy);
                }
    }

    tx1812_update(g_display);
}

/* ---- 按键处理（由游戏任务调用） ---- */
static void handle_keys(void)
{
    if (!gameover) {
        if (key_get_event(&k_left.base, KEY_DOWN) || key_get_event(&k_left.base, KEY_REPEAT))
            if (!coll(cur, cr, cc - 1, rot)) cc--;
        if (key_get_event(&k_right.base, KEY_DOWN)) {
            while (!coll(cur, cr - 1, cc, rot)) cr--;
            lock(); spawn();
        }
        if (key_get_event(&k_rot.base, KEY_DOWN)) {
            int n = (rot + 1) % 4;
            if (!coll(cur, cr, cc, n)) rot = n;
        }
        if (key_get_event(&k_down.base, KEY_DOWN) || key_get_event(&k_down.base, KEY_REPEAT))
            if (!coll(cur, cr, cc + 1, rot)) cc++;
        if (key_get_event(&k_drop.base, KEY_DOWN) || key_get_event(&k_drop.base, KEY_REPEAT))
            if (!coll(cur, cr - 1, cc, rot)) cr--;
    }
}

/* ---- 任务 ---- */
static void game_task(void *arg)
{
    (void)arg;
    srand(1); spawn();
    int tick = 0;

    while (1) {
        if (!gameover) {
            tick++;
            if (tick >= 15) {
                tick = 0;
                if (!coll(cur, cr - 1, cc, rot)) cr--;
                else { lock(); spawn(); }
            }
        }
        handle_keys();
        render();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ---- 按键扫描任务（1ms 间隔） ---- */
static void key_scan_task(void *arg)
{
    (void)arg;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1));
        key_tick(&k_left.base);
        key_tick(&k_right.base);
        key_tick(&k_rot.base);
        key_tick(&k_down.base);
        key_tick(&k_drop.base);
    }
}

void app_main(void)
{
    board_init();
    tx1812_set_brightness(g_display, 25);

    key_gpio_init(&k_left,  "left",  BTN_LEFT,  0);
    key_gpio_init(&k_right, "right", BTN_RIGHT, 0);
    key_gpio_init(&k_rot,   "rot",   BTN_ROT,   0);
    key_gpio_init(&k_down,  "down",  BTN_DOWN,  0);
    key_gpio_init(&k_drop,  "drop",  BTN_DROP,  0);

    xTaskCreate(game_task,    "tetris", 4096, NULL, 1, NULL);
    xTaskCreate(key_scan_task, "keys",   2048, NULL, 1, NULL);
}
