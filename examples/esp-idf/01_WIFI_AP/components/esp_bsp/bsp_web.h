#pragma once
#include "esp_err.h"
esp_err_t bsp_web_init(void);
esp_err_t bsp_web_start_event_task(void);
void bsp_web_get_ip(char out[16]);
