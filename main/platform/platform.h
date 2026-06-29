/* platform.h — 平台抽象层
 *
 * 驱动只调用这里的函数，不直接调用 ESP-IDF。
 * 换 MCU 时只需要重新实现这个文件。
 */

#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>
#include <stddef.h>

/* ===== 日志 ===== */
#define PLATFORM_LOG_ERROR  0
#define PLATFORM_LOG_WARN   1
#define PLATFORM_LOG_INFO   2
#define PLATFORM_LOG_DEBUG  3

void platform_log(int level, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

/* 快捷宏 */
#define PLOGE(tag, ...)  platform_log(PLATFORM_LOG_ERROR, tag, __VA_ARGS__)
#define PLOGW(tag, ...)  platform_log(PLATFORM_LOG_WARN,  tag, __VA_ARGS__)
#define PLOGI(tag, ...)  platform_log(PLATFORM_LOG_INFO,  tag, __VA_ARGS__)
#define PLOGD(tag, ...)  platform_log(PLATFORM_LOG_DEBUG, tag, __VA_ARGS__)

/* ===== 延时 ===== */
void platform_delay_us(uint32_t us);

/* ===== GPIO 输出 ===== */
void platform_gpio_init(int pin);
void platform_gpio_set(int pin, int level);

/* ===== GPIO 输入 & 中断 ===== */
#define PLATFORM_IRQ_RISING  1
#define PLATFORM_IRQ_FALLING 2
#define PLATFORM_IRQ_ANY     3

typedef void (*platform_gpio_isr_t)(void *arg);

void platform_gpio_init_input(int pin);
int  platform_gpio_read(int pin);
void platform_gpio_set_irq(int pin, int trigger, platform_gpio_isr_t isr, void *arg);
void platform_gpio_remove_irq(int pin);

/* ===== PWM (LEDC) ===== */
void platform_pwm_init(int gpio, int timer_idx, int channel_idx);
void platform_pwm_set_duty(int channel_idx, uint32_t duty);
void platform_pwm_update(int channel_idx);

/* ===== UART ===== */
void platform_uart_init(int uart_num, int tx, int rx, int baud);
int  platform_uart_write(int uart_num, const uint8_t *data, size_t len);
int  platform_uart_read(int uart_num, uint8_t *buf, size_t len, uint32_t timeout_ms);

/* ===== I2C ===== */
void platform_i2c_init(int sda, int scl, int freq_hz);
int  platform_i2c_write(uint8_t dev_addr, const uint8_t *data, size_t len);
int  platform_i2c_read(uint8_t dev_addr, uint8_t *buf, size_t len);

/* ===== ADC ===== */
void platform_adc_init(int gpio);
int  platform_adc_read_raw(void);
int  platform_adc_read_mv(void);

/* ===== SPI ===== */
void platform_spi_init(int host_id, int mosi, int miso, int sclk);
int  platform_spi_transmit(int host_id, const uint8_t *tx, uint8_t *rx, size_t len);

/* ===== 定时器（不透明句柄） ===== */
typedef void (*platform_timer_cb_t)(void *arg);
typedef struct platform_timer_s platform_timer_t;

platform_timer_t *platform_timer_create(platform_timer_cb_t cb, void *arg);
void              platform_timer_start(platform_timer_t *timer, uint64_t period_us, int periodic);
void              platform_timer_stop(platform_timer_t *timer);
void              platform_timer_delete(platform_timer_t *timer);

/* ===== RMT（不透明句柄） ===== */
typedef struct platform_rmt_encoder_s platform_rmt_encoder_t;
typedef struct platform_rmt_channel_s platform_rmt_channel_t;

void platform_rmt_new_byte_encoder(platform_rmt_encoder_t **enc,
                                    int t0h, int t0l,
                                    int t1h, int t1l,
                                    int msb_first);
void platform_rmt_new_tx_channel(platform_rmt_channel_t **chan,
                                  int gpio, int resolution_hz,
                                  int mem_block_sz);
void platform_rmt_channel_enable(platform_rmt_channel_t *chan);
void platform_rmt_channel_disable(platform_rmt_channel_t *chan);
void platform_rmt_transmit_bytes(platform_rmt_channel_t *chan,
                                  platform_rmt_encoder_t *enc,
                                  const uint8_t *data, size_t len);
void platform_rmt_wait_done(platform_rmt_channel_t *chan);
void platform_rmt_del_channel(platform_rmt_channel_t *chan);
void platform_rmt_del_encoder(platform_rmt_encoder_t *enc);

/* RMT 输出路由（动态切换 GPIO，避免重建通道） */
void platform_rmt_tx_route(int gpio);
void platform_rmt_tx_unroute(int gpio);

#endif /* PLATFORM_H */
