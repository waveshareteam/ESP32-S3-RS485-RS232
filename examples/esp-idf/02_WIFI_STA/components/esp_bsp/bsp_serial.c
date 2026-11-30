#include "bsp_serial.h"
#include "bsp_rtc.h"
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "serial";
typedef struct {
    uart_port_t port;
    uint32_t baud;
    bool hex;
    SemaphoreHandle_t mutex;
} serial_t;
static serial_t ports[2] = {{.port=UART_NUM_1, .baud=9600}, {.port=UART_NUM_2, .baud=9600}};

esp_err_t bsp_serial_send(unsigned channel, const uint8_t *data, size_t len)
{
    if (channel < 1 || channel > 2 || (!data && len)) return ESP_ERR_INVALID_ARG;
    if (!len) return ESP_OK;
    serial_t *p = &ports[channel-1];
    xSemaphoreTake(p->mutex, portMAX_DELAY);
    int written = uart_write_bytes(p->port, data, len);
    // Wait for the whole frame; a fixed 20 ms timeout truncates slow frames.
    uint32_t wait_ms = (uint32_t)(((uint64_t)len * 10000 + p->baud - 1) / p->baud) + 100;
    esp_err_t err = uart_wait_tx_done(p->port, pdMS_TO_TICKS(wait_ms));
    xSemaphoreGive(p->mutex);
    return written == (int)len ? err : ESP_FAIL;
}

esp_err_t bsp_serial_set_baud(unsigned channel, uint32_t baud)
{
    if (channel < 1 || channel > 2 || baud < 300 || baud > 5000000) return ESP_ERR_INVALID_ARG;
    serial_t *p = &ports[channel-1];
    xSemaphoreTake(p->mutex, portMAX_DELAY);
    esp_err_t err = uart_set_baudrate(p->port, baud);
    if (err == ESP_OK) p->baud = baud;
    xSemaphoreGive(p->mutex);
    return err;
}

uint32_t bsp_serial_get_baud(unsigned channel)
{
    serial_t *p = &ports[channel-1];
    xSemaphoreTake(p->mutex, portMAX_DELAY);
    uint32_t baud = p->baud;
    xSemaphoreGive(p->mutex);
    return baud;
}

void bsp_serial_set_hex(unsigned channel, bool hex)
{
    serial_t *p = &ports[channel-1];
    xSemaphoreTake(p->mutex, portMAX_DELAY);
    p->hex = hex;
    xSemaphoreGive(p->mutex);
}

static void receive_task(void *arg)
{
    unsigned channel = (unsigned)(uintptr_t)arg;
    serial_t *p = &ports[channel-1];
    uint8_t data[1000];
    for (;;) {
        xSemaphoreTake(p->mutex, portMAX_DELAY);
        size_t available = 0;
        uart_get_buffered_data_len(p->port, &available);
        if (available) {
            uint32_t us = channel == 1 ? ((10000000UL + p->baud - 1) / p->baud) * 16 : 2000;
            if (us < 50) us = 50;
            if (us >= 1000) vTaskDelay(pdMS_TO_TICKS((us + 999) / 1000));
            else esp_rom_delay_us(us);
            uart_get_buffered_data_len(p->port, &available);
            size_t limit = channel == 1 ? sizeof(data) : 255;
            if (available > limit) available = limit;
            int n = uart_read_bytes(p->port, data, available, 0);
            if (n > 0) {
                ESP_LOGI(TAG, "RS%s received %d bytes", channel == 1 ? "485" : "232", n);
                ESP_LOG_BUFFER_HEX_LEVEL(TAG, data, n, ESP_LOG_INFO);
                ws_log_append(channel, bsp_rtc_now(), data, n, p->hex);
            }
        }
        xSemaphoreGive(p->mutex);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

esp_err_t bsp_serial_init(void)
{
    for (unsigned i = 0; i < 2; i++) {
        serial_t *p = &ports[i];
        p->mutex = xSemaphoreCreateMutex();
        if (!p->mutex) return ESP_ERR_NO_MEM;
        uart_config_t cfg = {
            .baud_rate = 9600, .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
        };
        ESP_RETURN_ON_ERROR(uart_param_config(p->port, &cfg), TAG, "UART config");
        ESP_RETURN_ON_ERROR(uart_set_pin(p->port, i ? WS_RS232_TX_GPIO : WS_RS485_TX_GPIO,
            i ? WS_RS232_RX_GPIO : WS_RS485_RX_GPIO, i ? UART_PIN_NO_CHANGE : WS_RS485_DE_GPIO,
            UART_PIN_NO_CHANGE), TAG, "UART pins");
        ESP_RETURN_ON_ERROR(uart_driver_install(p->port, 4096, 0, 0, NULL, 0), TAG, "UART driver");
        ESP_RETURN_ON_ERROR(uart_set_mode(p->port, i ? UART_MODE_UART : UART_MODE_RS485_HALF_DUPLEX), TAG, "UART mode");
        ESP_RETURN_ON_ERROR(uart_set_rx_full_threshold(p->port, 1), TAG, "RX threshold");
        ESP_RETURN_ON_ERROR(uart_set_rx_timeout(p->port, 2), TAG, "RX timeout");
        if (xTaskCreate(receive_task, i ? "rs232_rx" : "rs485_rx", 4096,
                        (void *)(uintptr_t)(i+1), 3, NULL) != pdPASS) return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
