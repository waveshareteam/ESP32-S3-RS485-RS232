#include "bsp_common.h"
#include "bsp_serial.h"
#include "bsp_rtc.h"
#include "bsp_web.h"
#include "bsp_ble.h"

void app_main(void)
{
    ESP_ERROR_CHECK(ws_logs_init());
    ESP_ERROR_CHECK(bsp_rtc_init());
    ESP_ERROR_CHECK(bsp_rtc_start_task());
    ESP_ERROR_CHECK(bsp_serial_init());
    ESP_ERROR_CHECK(bsp_web_init());
    ESP_ERROR_CHECK(bsp_web_start_event_task());
    ESP_ERROR_CHECK(bsp_ble_init());
}
