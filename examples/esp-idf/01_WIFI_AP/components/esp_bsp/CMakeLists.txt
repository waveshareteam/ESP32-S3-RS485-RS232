idf_component_register(SRCS "bsp_common.c" "bsp_serial.c" "bsp_rtc.c" "bsp_web.c" "bsp_ble.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi esp_http_server esp_netif nvs_flash driver esp_timer bt json
    EMBED_TXTFILES "root.html" "rtc.html")
