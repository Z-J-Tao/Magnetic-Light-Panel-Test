# Lighter — 16×16 LED 灯珠屏点亮程序

## 功能

上电后自动将 **16×16 LED 灯珠屏** 全部点亮为白色并保持常亮。

## 硬件平台

- **MCU**：ESP32-C6
- **灯珠**：TX1812 RGB LED（16×16 矩阵）
- **驱动方式**：8 路 RMT 并行 + SN74HC541 Bank 切换

## 引脚连接

### 数据线（8 路并行）

| GPIO    | 逻辑行 Y | 说明            |
| ------- | -------- | --------------- |
| GPIO 7  | 0        | 第 1 条灯带数据 |
| GPIO 6  | 1        | 第 2 条灯带数据 |
| GPIO 5  | 2        | 第 3 条灯带数据 |
| GPIO 4  | 3        | 第 4 条灯带数据 |
| GPIO 22 | 4        | 第 5 条灯带数据 |
| GPIO 23 | 5        | 第 6 条灯带数据 |
| GPIO 15 | 6        | 第 7 条灯带数据 |
| GPIO 3  | 7        | 第 8 条灯带数据 |

### Bank 选择线

| GPIO   | 功能          |
| ------ | ------------- |
| GPIO 0 | Bank 选择位 0 |
| GPIO 2 | Bank 选择位 1 |

### Bank 真值表

| IO0 | IO2 | 选中的物理行        |
| --- | --- | ------------------- |
| 0   | 1   | Bank 0 — 第 0~7 行  |
| 1   | 0   | Bank 1 — 第 8~15 行 |

## 显示参数

| 参数     | 值   |
| -------- | ---- |
| 宽度     | 16   |
| 高度     | 16   |
| 总像素   | 256  |
| Bank 数  | 2    |

## 程序流程

```
board_init()            → 初始化 GPIO、RMT、TX1812 显示驱动
tx1812_set_brightness() → 设置亮度（0~25）
tx1812_set_front_color() → 设置前景色为白色
tx1812_draw_point()     → 遍历 16×16 = 256 个像素全部写入白色
tx1812_update()         → 刷新到硬件
while(1)                → 保持常亮
```

## 编译与烧录

```bash
idf.py set-target esp32c6
idf.py build
idf.py -p COMx flash
```

## 文件结构

```
main/
├── Lighter.c          # 主程序入口
├── board/             # 板级初始化（按键 + 显示）
│   ├── board.c
│   └── board.h
├── driver/
│   ├── tx1812/        # TX1812 LED 矩阵驱动
│   │   ├── tx1812.c/h       # 基类（显存、绘图）
│   │   ├── tx1812_rmt.c/h   # RMT 后端
│   │   └── tx1812_font.c/h  # 字库
│   ├── led/           # LED 驱动（分层结构参考）
│   └── key/           # 按键驱动
└── platform/          # 平台抽象层
    ├── platform.h
    └── platform_esp32.c
```
