/* platform_esp32.c — ESP32 (ESP-IDF v6.0) 平台实现 */

#include "platform.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/uart.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "driver/rmt_tx.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include "soc/gpio_sig_map.h"
#include "esp_rom_gpio.h"
#include <stdlib.h>

static const char *TAG = "platform";

/* ==================================================================
 *  日志
 * ================================================================*/

void platform_log(int level, const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    switch (level) {
        case PLATFORM_LOG_ERROR:   esp_log_writev(ESP_LOG_ERROR,   tag, fmt, ap); break;
        case PLATFORM_LOG_WARN:    esp_log_writev(ESP_LOG_WARN,    tag, fmt, ap); break;
        case PLATFORM_LOG_INFO:    esp_log_writev(ESP_LOG_INFO,    tag, fmt, ap); break;
        case PLATFORM_LOG_DEBUG:   esp_log_writev(ESP_LOG_DEBUG,   tag, fmt, ap); break;
        default:                   esp_log_writev(ESP_LOG_INFO,    tag, fmt, ap); break;
    }
    va_end(ap);
}

/* ==================================================================
 *  延时
 * ================================================================*/

void platform_delay_us(uint32_t us)
{
    esp_rom_delay_us(us);
}

/* ==================================================================
 *  GPIO 输出
 * ================================================================*/

void platform_gpio_init(int pin)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

void platform_gpio_set(int pin, int level)
{
    gpio_set_level(pin, level);
}

/* ==================================================================
 *  GPIO 输入 & 中断
 * ================================================================*/

static int s_gpio_isr_installed = 0;

void platform_gpio_init_input(int pin)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
}

int platform_gpio_read(int pin)
{
    return gpio_get_level(pin);
}

void platform_gpio_set_irq(int pin, int trigger, platform_gpio_isr_t isr, void *arg)
{
    if (!s_gpio_isr_installed) {
        gpio_install_isr_service(0);
        s_gpio_isr_installed = 1;
    }

    int trig_mode;
    switch (trigger) {
        case PLATFORM_IRQ_RISING:  trig_mode = GPIO_INTR_POSEDGE;  break;
        case PLATFORM_IRQ_FALLING: trig_mode = GPIO_INTR_NEGEDGE;  break;
        case PLATFORM_IRQ_ANY:     trig_mode = GPIO_INTR_ANYEDGE;  break;
        default:                   return;
    }

    gpio_set_intr_type(pin, trig_mode);
    gpio_isr_handler_add(pin, isr, arg);
}

void platform_gpio_remove_irq(int pin)
{
    gpio_isr_handler_remove(pin);
}

/* ==================================================================
 *  PWM (LEDC)
 * ================================================================*/

void platform_pwm_init(int gpio, int timer_idx, int channel_idx)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num       = timer_idx,
        .freq_hz         = 5000,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer_cfg);

    ledc_channel_config_t ch_cfg = {
        .gpio_num       = gpio,
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = channel_idx,
        .timer_sel      = timer_idx,
        .duty           = 0,
        .hpoint         = 0,
    };
    ledc_channel_config(&ch_cfg);
}

void platform_pwm_set_duty(int channel_idx, uint32_t duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, channel_idx, duty);
}

void platform_pwm_update(int channel_idx)
{
    ledc_update_duty(LEDC_LOW_SPEED_MODE, channel_idx);
}

/* ==================================================================
 *  UART
 * ================================================================*/
#define UART_BUF_SIZE  1024

void platform_uart_init(int uart_num, int tx, int rx, int baud)
{
    uart_config_t cfg = {
        .baud_rate  = baud,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(uart_num, &cfg);
    uart_set_pin(uart_num, tx, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(uart_num, UART_BUF_SIZE, UART_BUF_SIZE, 0, NULL, 0);
}

int platform_uart_write(int uart_num, const uint8_t *data, size_t len)
{
    return uart_write_bytes(uart_num, data, len);
}

int platform_uart_read(int uart_num, uint8_t *buf, size_t len, uint32_t timeout_ms)
{
    return uart_read_bytes(uart_num, buf, len, timeout_ms / portTICK_PERIOD_MS);
}

/* ==================================================================
 *  I2C
 * ================================================================*/

static i2c_port_t s_i2c_port = -1;

void platform_i2c_init(int sda, int scl, int freq_hz)
{
    s_i2c_port = I2C_NUM_0;

    i2c_config_t cfg = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = sda,
        .scl_io_num       = scl,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = freq_hz,
    };
    i2c_param_config(s_i2c_port, &cfg);
    i2c_driver_install(s_i2c_port, I2C_MODE_MASTER, 0, 0, 0);
}

int platform_i2c_write(uint8_t dev_addr, const uint8_t *data, size_t len)
{
    return i2c_master_write_to_device(s_i2c_port, dev_addr, data, len, 1000 / portTICK_PERIOD_MS);
}

int platform_i2c_read(uint8_t dev_addr, uint8_t *buf, size_t len)
{
    return i2c_master_read_from_device(s_i2c_port, dev_addr, buf, len, 1000 / portTICK_PERIOD_MS);
}

/* ==================================================================
 *  ADC
 * ================================================================*/

static adc_oneshot_unit_handle_t s_adc_handle = NULL;
static int                       s_adc_ch     = -1;

/* GPIO → ADC1 channel 映射（ESP32-C6） */
static int gpio_to_adc1_ch(int gpio)
{
    switch (gpio) {
        case 0:  return 0;   /* ADC1_CH0 */
        case 1:  return 1;   /* ADC1_CH1 */
        case 2:  return 2;   /* ADC1_CH2 */
        case 3:  return 3;   /* ADC1_CH3 */
        case 4:  return 4;   /* ADC1_CH4 */
        case 5:  return 5;   /* ADC1_CH5 */
        default: return -1;
    }
}

void platform_adc_init(int gpio)
{
    if (s_adc_handle != NULL) return;

    s_adc_ch = gpio_to_adc1_ch(gpio);
    if (s_adc_ch < 0) return;

    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_new_unit(&unit_cfg, &s_adc_handle);

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    adc_oneshot_config_channel(s_adc_handle, s_adc_ch, &chan_cfg);
}

int platform_adc_read_raw(void)
{
    if (s_adc_handle == NULL || s_adc_ch < 0) return -1;
    int raw = 0;
    adc_oneshot_read(s_adc_handle, s_adc_ch, &raw);
    return raw;
}

int platform_adc_read_mv(void)
{
    if (s_adc_handle == NULL || s_adc_ch < 0) return -1;
    int raw = 0;
    adc_oneshot_read(s_adc_handle, s_adc_ch, &raw);
    /* ESP32-C6: 12-bit, 0-2500 mV typical range with 12dB atten */
    return (raw * 2500) / 4095;
}

/* ==================================================================
 *  SPI
 * ================================================================*/

static spi_device_handle_t s_spi_handle[2] = { NULL, NULL };

void platform_spi_init(int host_id, int mosi, int miso, int sclk)
{
    spi_bus_config_t bus_cfg = {
        .mosi_io_num     = mosi,
        .miso_io_num     = miso,
        .sclk_io_num     = sclk,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = 4096,
    };
    spi_bus_initialize((spi_host_device_t)host_id, &bus_cfg, SPI_DMA_CH_AUTO);

    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 5 * 1000 * 1000,  /* 5 MHz */
        .mode           = 0,
        .spics_io_num   = -1,               /* 用户软件控制 CS */
        .queue_size     = 1,
    };
    spi_bus_add_device((spi_host_device_t)host_id, &dev_cfg, &s_spi_handle[host_id]);
}

int platform_spi_transmit(int host_id, const uint8_t *tx, uint8_t *rx, size_t len)
{
    spi_transaction_t t = {
        .length    = len * 8,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    return spi_device_transmit(s_spi_handle[host_id], &t);
}

/* ==================================================================
 *  定时器
 * ================================================================*/

struct platform_timer_s {
    esp_timer_handle_t handle;
};

static void timer_dispatch(void *arg)
{
    platform_timer_t *t = (platform_timer_t *)arg;
    /* 用户回调通过 esp_timer_create 的 arg 注册 */
    (void)t;
}

platform_timer_t *platform_timer_create(platform_timer_cb_t cb, void *arg)
{
    platform_timer_t *t = (platform_timer_t *)malloc(sizeof(platform_timer_t));
    if (!t) return NULL;

    esp_timer_create_args_t args = {
        .callback = cb,
        .arg      = arg,
        .name     = "platform_timer",
    };
    esp_timer_create(&args, &t->handle);
    return t;
}

void platform_timer_start(platform_timer_t *timer, uint64_t period_us, int periodic)
{
    if (periodic)
        esp_timer_start_periodic(timer->handle, period_us);
    else
        esp_timer_start_once(timer->handle, period_us);
}

void platform_timer_stop(platform_timer_t *timer)
{
    esp_timer_stop(timer->handle);
}

void platform_timer_delete(platform_timer_t *timer)
{
    if (!timer) return;
    esp_timer_delete(timer->handle);
    free(timer);
}

/* ==================================================================
 *  RMT
 * ================================================================*/

struct platform_rmt_encoder_s { rmt_encoder_handle_t h; };
struct platform_rmt_channel_s { rmt_channel_handle_t   h; };

/* 单实例静态存储，避免 malloc */
static platform_rmt_encoder_t s_rmt_enc_storage;
static platform_rmt_channel_t s_rmt_chan_storage;

void platform_rmt_new_byte_encoder(platform_rmt_encoder_t **enc,
                                    int t0h, int t0l,
                                    int t1h, int t1l,
                                    int msb_first)
{
    *enc = &s_rmt_enc_storage;
    rmt_bytes_encoder_config_t cfg = {
        .bit0 = { .level0 = 1, .duration0 = t0h, .level1 = 0, .duration1 = t0l },
        .bit1 = { .level0 = 1, .duration0 = t1h, .level1 = 0, .duration1 = t1l },
        .flags.msb_first = msb_first,
    };
    rmt_new_bytes_encoder(&cfg, &(*enc)->h);
}

void platform_rmt_new_tx_channel(platform_rmt_channel_t **chan,
                                  int gpio, int resolution_hz,
                                  int mem_block_sz)
{
    *chan = &s_rmt_chan_storage;
    rmt_tx_channel_config_t cfg = {
        .clk_src          = RMT_CLK_SRC_DEFAULT,
        .gpio_num         = (gpio_num_t)gpio,
        .mem_block_symbols = mem_block_sz,
        .resolution_hz    = resolution_hz,
        .intr_priority    = 1,          /* IDF v6.0 要求 > 0 */
        .trans_queue_depth = 4,
        .flags.invert_out  = false,
        .flags.with_dma    = false,
    };
    rmt_new_tx_channel(&cfg, &(*chan)->h);
}

void platform_rmt_channel_enable(platform_rmt_channel_t *chan)
{
    rmt_enable(chan->h);
}

void platform_rmt_channel_disable(platform_rmt_channel_t *chan)
{
    rmt_disable(chan->h);
}

void platform_rmt_transmit_bytes(platform_rmt_channel_t *chan,
                                  platform_rmt_encoder_t *enc,
                                  const uint8_t *data, size_t len)
{
    rmt_transmit_config_t cfg = {
        .loop_count = 0,
        .flags = { .eot_level = 0, .queue_nonblocking = false },
    };
    rmt_transmit(chan->h, enc->h, data, len, &cfg);
}

void platform_rmt_wait_done(platform_rmt_channel_t *chan)
{
    rmt_tx_wait_all_done(chan->h, portMAX_DELAY);
}

void platform_rmt_del_channel(platform_rmt_channel_t *chan)
{
    if (chan) rmt_del_channel(chan->h);
}

void platform_rmt_del_encoder(platform_rmt_encoder_t *enc)
{
    if (enc) rmt_del_encoder(enc->h);
}

/* ===== RMT 输出路由 ===== */

void platform_rmt_tx_route(int gpio)
{
    esp_rom_gpio_connect_out_signal(gpio, RMT_SIG_OUT0_IDX, false, false);
}

void platform_rmt_tx_unroute(int gpio)
{
    /* 断开 RMT 信号，恢复 GPIO 普通输出并拉低 */
    esp_rom_gpio_connect_out_signal(gpio, SIG_GPIO_OUT_IDX, false, false);
    gpio_set_level(gpio, 0);
}
