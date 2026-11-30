#pragma once
#include "bsp_common.h"
esp_err_t bsp_serial_init(void);
esp_err_t bsp_serial_send(unsigned channel, const uint8_t *data, size_t len);
esp_err_t bsp_serial_set_baud(unsigned channel, uint32_t baud);
uint32_t bsp_serial_get_baud(unsigned channel);
void bsp_serial_set_hex(unsigned channel, bool hex);
