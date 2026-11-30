#ifndef BSP_COMMON_H
#define BSP_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_http_server.h"

#define SERIAL_LOG_MAX 1000
#define EVENT_MAX 10
#define HTTP_BUF_MAX 4096

#define WS_I2C_SCL_IO 38
#define WS_I2C_SDA_IO 39
#define WS_I2C_NUM 0
#define WS_I2C_FREQ_HZ 100000
#define WS_I2C_TIMEOUT_MS 1000

#define WS_RS485_TX_GPIO 17
#define WS_RS485_RX_GPIO 18
#define WS_RS485_DE_GPIO 21
#define WS_RS232_TX_GPIO 15
#define WS_RS232_RX_GPIO 16

// STA router credentials. Edit here before building the firmware.
#define WS_STA_SSID "YOUR_WIFI_SSID"
#define WS_STA_PASS "YOUR_WIFI_PASSWORD"

/**
 * @brief Calendar time used by the local RTC and scheduler.
 */
typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t dotw;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} datetime_t;

/**
 * @brief Supported scheduled event repetition modes.
 */
typedef enum {
    REP_NONE = 0,
    REP_MILLISECONDS = 1,
    REP_SECONDS = 2,
    REP_MINUTES = 3,
    REP_HOURS = 4,
    REP_EVERYDAY = 5,
    REP_WEEKLY = 6,
    REP_MONTHLY = 7,
} repetition_event_t;

/**
 * @brief Parsed serial payload used by Web handlers and schedulers.
 */
typedef struct {
    uint8_t type;
    uint8_t *data;
    size_t len;
} serial_payload_t;

extern const char *const ws_week_names[7];

/** @brief Convert a BCD byte to decimal. */
uint8_t ws_bcd_to_dec(uint8_t v);

/** @brief Convert a decimal byte to BCD. */
uint8_t ws_dec_to_bcd(uint8_t v);

/** @brief Find a marker in text and parse one value from it. */
bool ws_scan_marker(const char *text, const char *marker, const char *format, ...);

/** @brief Convert two hexadecimal characters into one byte. */
uint8_t ws_hex_byte(char high, char low);

/** @brief Format a datetime value into a caller-provided buffer. */
void ws_datetime_to_str(char *out, size_t len, datetime_t t);

/** @brief Add seconds to a lightweight datetime value. */
datetime_t ws_datetime_add_seconds(datetime_t t, uint32_t add);

/** @brief Decode a URL-encoded string in place. */
void ws_url_decode(char *s);

/** @brief Read and URL-decode a query argument from an HTTP request. */
bool ws_get_query_arg(httpd_req_t *req, const char *name, char *out, size_t out_len);

/** @brief Allocate serial log buffers and synchronization primitives. */
esp_err_t ws_logs_init(void);

/** @brief Clear one serial channel log. */
void ws_log_clear(uint8_t channel);

/** @brief Append one serial frame to a channel log. */
void ws_log_append(uint8_t channel, datetime_t now, const uint8_t *data, size_t len, bool hex);

/** @brief Send one channel log as JSON and clear it. */
esp_err_t ws_log_send_json_and_clear(httpd_req_t *req, uint8_t channel);

#endif
