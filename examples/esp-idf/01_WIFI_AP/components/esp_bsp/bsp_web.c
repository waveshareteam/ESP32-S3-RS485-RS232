#include "bsp_web.h"
#include "bsp_common.h"
#include "bsp_serial.h"
#include "bsp_rtc.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs_flash.h"

static const char *TAG = "web";
extern const uint8_t root_html_start[] asm("_binary_root_html_start");
extern const uint8_t root_html_end[] asm("_binary_root_html_end");
extern const uint8_t rtc_html_start[] asm("_binary_rtc_html_start");
extern const uint8_t rtc_html_end[] asm("_binary_rtc_html_end");
static httpd_handle_t server;
static SemaphoreHandle_t event_mutex;
static esp_netif_t *netif;
typedef struct {
    bool used;
    datetime_t time;
    serial_payload_t payload;
    repetition_event_t repeat;
    uint32_t repeat_ms;
    int64_t last_fire_us;
} rtc_event_t;
static rtc_event_t events[EVENT_MAX];
static unsigned event_count;

static esp_err_t text_reply(httpd_req_t *req, esp_err_t err)
{
    httpd_resp_set_status(req, err == ESP_OK ? "200 OK" : "400 Bad Request");
    return httpd_resp_sendstr(req, err == ESP_OK ? "OK" : "ERROR");
}

static esp_err_t json_reply(httpd_req_t *req, cJSON *json)
{
    char *encoded = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    if (!encoded) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No memory");
    httpd_resp_set_type(req, "application/json");
    esp_err_t err = httpd_resp_sendstr(req, encoded);
    free(encoded);
    return err;
}

// Two spaces before the next marker delimit Arduino request payloads.
static bool parse_payload(const char *text, serial_payload_t *p)
{
    memset(p, 0, sizeof(*p));
    unsigned type;
    if (!ws_scan_marker(text, "Data Type: ", "Data Type: %u", &type) || type > 1) return false;
    const char *start = strstr(text, "Serial Data: ");
    bool scheduled = start != NULL;
    if (!start) start = strstr(text, "RS485 Data: ");
    if (!start) start = strstr(text, "RS232 Data: ");
    if (!start) return false;
    start = strstr(start, ": ") + 2;
    const char *end = strstr(start, scheduled ? "  \nData Type: " : "  \nWeb End");
    if (!end && scheduled) end = strstr(start, "  Data Type: ");
    if (!end && !scheduled) end = strstr(start, "  Web End");
    if (!end) return false;
    size_t n = end - start;
    p->data = malloc(n + 1);
    if (!p->data) return false;
    p->type = type;
    if (!type) { memcpy(p->data, start, n); p->len = n; return true; }
    int high = -1;
    for (const char *s = start; s < end; s++) {
        if (isspace((unsigned char)*s)) continue;
        if (!isxdigit((unsigned char)*s)) { free(p->data); p->data = NULL; return false; }
        if (high < 0) high = *s;
        else { p->data[p->len++] = ws_hex_byte(high, *s); high = -1; }
    }
    if (high >= 0) p->data[p->len++] = ws_hex_byte(high, '0');
    return true;
}

static bool parse_rtc_config(const char *text, datetime_t *dt)
{
    int y, mo, d, w, h, mi, s;
    if (sscanf(text, "Date: %d/%d/%d", &y, &mo, &d) != 3) {
        return false;
    }
    if (!ws_scan_marker(text, "Week: ", "Week: %d", &w)) {
        return false;
    }
    const char *time_field = strstr(text, "Time: ");
    if (!time_field || sscanf(time_field, "Time: %d:%d:%d", &h, &mi, &s) != 3) {
        return false;
    }
    if (y < 1970 || y > 2069 || mo < 1 || mo > 12 || d < 1 || d > 31 || w < 0 || w > 6 || h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) {
        return false;
    }
    *dt = (datetime_t){(uint16_t)y, (uint8_t)mo, (uint8_t)d, (uint8_t)w, (uint8_t)h, (uint8_t)mi, (uint8_t)s};
    return true;
}



static bool parse_event(const char *text, rtc_event_t *e)
{
    memset(e, 0, sizeof(*e));
    unsigned repeat;
    if (!parse_rtc_config(text, &e->time) ||
        !ws_scan_marker(text, "Cycle: ", "Cycle: %u", &repeat) || repeat > 7) return false;
    e->repeat = repeat;
    if (repeat >= REP_MILLISECONDS && repeat <= REP_HOURS) {
        unsigned long duration;
        const uint32_t factors[] = {0, 1, 1000, 60000, 3600000};
        if (!ws_scan_marker(text, "Cycle Duration: ", "Cycle Duration: %lu", &duration) ||
            !duration || duration > UINT32_MAX / factors[repeat]) return false;
        e->repeat_ms = duration * factors[repeat];
    }
    if (!parse_payload(text, &e->payload)) return false;
    e->used = true;
    e->last_fire_us = esp_timer_get_time();
    return true;
}

static bool event_time_matches(const rtc_event_t *event)
{
    datetime_t now = bsp_rtc_now();
    switch (event->repeat) {
    case REP_EVERYDAY:
        return event->time.hour == now.hour && event->time.minute == now.minute && event->time.second == now.second;
    case REP_WEEKLY:
        return event->time.dotw == now.dotw && event->time.hour == now.hour &&
               event->time.minute == now.minute && event->time.second == now.second;
    case REP_MONTHLY:
        return event->time.day == now.day && event->time.hour == now.hour &&
               event->time.minute == now.minute && event->time.second == now.second;
    case REP_NONE:
        return event->time.year == now.year && event->time.month == now.month &&
               event->time.day == now.day && event->time.hour == now.hour &&
               event->time.minute == now.minute && event->time.second == now.second;
    default:
        return event->repeat_ms > 0 && (esp_timer_get_time() - event->last_fire_us) / 1000 >= event->repeat_ms;
    }
}



// event_mutex held; IDs always match the visible list order.
static void remove_event(unsigned index)
{
    free(events[index].payload.data);
    memmove(&events[index], &events[index+1], (event_count-index-1) * sizeof(events[0]));
    memset(&events[--event_count], 0, sizeof(events[0]));
}

static void event_task(void *arg)
{
    int last_second = -1;
    for (;;) {
        datetime_t now = bsp_rtc_now();
        xSemaphoreTake(event_mutex, portMAX_DELAY);
        for (unsigned i = 0; i < event_count;) {
            rtc_event_t *e = &events[i];
            bool interval = e->repeat >= REP_MILLISECONDS && e->repeat <= REP_HOURS;
            if ((interval || now.second != last_second) && event_time_matches(e)) {
                esp_err_t err = bsp_serial_send(1, e->payload.data, e->payload.len);
                if (err != ESP_OK) ESP_LOGW(TAG, "Event send: %s", esp_err_to_name(err));
                e->last_fire_us = esp_timer_get_time();
                if (e->repeat == REP_NONE) { remove_event(i); continue; }
            }
            i++;
        }
        xSemaphoreGive(event_mutex);
        last_second = now.second;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static esp_err_t time_events(httpd_req_t *req)
{
    cJSON *json = cJSON_CreateObject();
    if (!json) return ESP_ERR_NO_MEM;
    datetime_t now = bsp_rtc_now();
    char ts[80];
    snprintf(ts, sizeof(ts), " %u/%u/%u  %s  %u:%u:%u", now.year, now.month, now.day,
             ws_week_names[now.dotw < 7 ? now.dotw : 0], now.hour, now.minute, now.second);
    cJSON_AddStringToObject(json, "time", ts);
    static const char *cycles[] = {"Aperiodicity", "Milliseconds", "Seconds", "Minutes", "Hours", "Everyday", "Weekly", "Monthly"};
    xSemaphoreTake(event_mutex, portMAX_DELAY);
    cJSON_AddNumberToObject(json, "eventCount", event_count);
    for (unsigned i = 0; i < event_count; i++) {
        rtc_event_t *e = &events[i];
        size_t capacity = e->payload.len * 5 + 256;
        char *desc = calloc(1, capacity);
        if (!desc) continue;
        ws_datetime_to_str(ts, sizeof(ts), e->time);
        size_t used = snprintf(desc, capacity, "Event %u : %s \n    RS485 Send Data (%s):\n        ",
                               i+1, ts, e->payload.type ? "hex" : "char");
        for (size_t j = 0; j < e->payload.len; j++) {
            if (e->payload.type) used += snprintf(desc+used, capacity-used, "0x%02X ", e->payload.data[j]);
            else desc[used++] = e->payload.data[j];
        }
        const uint32_t factors[] = {1, 1, 1000, 60000, 3600000};
        if (e->repeat >= 1 && e->repeat <= 4)
            snprintf(desc+used, capacity-used, "\n    ----- %lu %s\n", (unsigned long)(e->repeat_ms/factors[e->repeat]), cycles[e->repeat]);
        else snprintf(desc+used, capacity-used, "\n    ----- %s\n", cycles[e->repeat]);
        char key[24];
        snprintf(key, sizeof(key), "eventStr%u", i+1);
        cJSON_AddStringToObject(json, key, desc);
        free(desc);
    }
    xSemaphoreGive(event_mutex);
    return json_reply(req, json);
}

static esp_err_t request_handler(httpd_req_t *req)
{
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    char path[40];
    size_t n = strcspn(req->uri, "?");
    if (n >= sizeof(path)) return text_reply(req, ESP_ERR_INVALID_ARG);
    memcpy(path, req->uri, n); path[n] = 0;
    if (!strcmp(path, "/") || !strcmp(path, "/RTC_Event")) {
        bool rtc = strcmp(path, "/") != 0;
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        return httpd_resp_send(req, (const char *)(rtc ? rtc_html_start : root_html_start),
                              rtc ? rtc_html_end-rtc_html_start : root_html_end-root_html_start);
    }
    if (!strcmp(path, "/getRateConfig")) {
        cJSON *json = cJSON_CreateObject();
        if (!json) return ESP_ERR_NO_MEM;
        char rate[16];
        snprintf(rate, sizeof(rate), "%lu", (unsigned long)bsp_serial_get_baud(1));
        cJSON_AddStringToObject(json, "rs485_baud", rate);
        snprintf(rate, sizeof(rate), "%lu", (unsigned long)bsp_serial_get_baud(2));
        cJSON_AddStringToObject(json, "rs232_baud", rate);
        return json_reply(req, json);
    }
    if (!strcmp(path, "/getTimeAndEvent")) return time_events(req);
    if (!strcmp(path, "/getRS485Data") || !strcmp(path, "/getRS232Data")) {
        httpd_resp_set_type(req, "application/json");
        return ws_log_send_json_and_clear(req, strstr(path,"485") ? 1 : 2);
    }
    if (!strcmp(path, "/DeleteEvent")) {
        char id[16], *end;
        if (!ws_get_query_arg(req,"id",id,sizeof(id))) return text_reply(req, ESP_ERR_INVALID_ARG);
        long index = strtol(id, &end, 10)-1;
        xSemaphoreTake(event_mutex, portMAX_DELAY);
        bool valid = !*end && index >= 0 && index < event_count;
        if (valid) remove_event(index);
        xSemaphoreGive(event_mutex);
        return text_reply(req, valid ? ESP_OK : ESP_ERR_INVALID_ARG);
    }
    char *text = malloc(HTTP_BUF_MAX);
    if (!text) return text_reply(req, ESP_ERR_NO_MEM);
    esp_err_t err = ESP_ERR_INVALID_ARG;
    if (ws_get_query_arg(req, "data", text, HTTP_BUF_MAX)) {
        unsigned channel = strstr(path, "232") ? 2 : 1;
        if (strstr(path, "SetBaudRate")) {
            unsigned long baud;
            const char *marker = channel == 1 ? "RS485 BaudRate: " : "RS232 BaudRate: ";
            const char *p = strstr(text, marker);
            if (p && sscanf(p+strlen(marker), "%lu", &baud) == 1) err = bsp_serial_set_baud(channel, baud);
        } else if (strstr(path, "SetConfig")) {
            unsigned type;
            if (ws_scan_marker(text, "Data Type: ", "Data Type: %u", &type) && type <= 1) {
                bsp_serial_set_hex(channel, type); err = ESP_OK;
            }
        } else if (strstr(path, "Send")) {
            serial_payload_t p;
            if (parse_payload(text, &p)) {
                err = bsp_serial_send(channel, p.data, p.len); free(p.data);
            }
        } else if (!strcmp(path, "/SetRtcTime")) {
            datetime_t t;
            if (parse_rtc_config(text, &t)) { err = bsp_rtc_set(t); }
        } else if (!strcmp(path, "/NewEvent")) {
            rtc_event_t e;
            if (parse_event(text, &e)) {
                xSemaphoreTake(event_mutex, portMAX_DELAY);
                if (event_count < EVENT_MAX) { events[event_count++] = e; err = ESP_OK; }
                else free(e.payload.data);
                xSemaphoreGive(event_mutex);
            }
        }
    }
    free(text);
    return text_reply(req, err);
}

void bsp_web_get_ip(char out[16])
{
    esp_netif_ip_info_t ip = {0};
    if (netif) esp_netif_get_ip_info(netif, &ip);
    snprintf(out, 16, IPSTR, IP2STR(&ip.ip));
}

#ifdef WS_WIFI_STA
static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = data;
        ESP_LOGI(TAG, "Open http://" IPSTR, IP2STR(&event->ip_info.ip));
    }
}
#endif

esp_err_t bsp_web_init(void)
{
    event_mutex = xSemaphoreCreateMutex();
    if (!event_mutex) return ESP_ERR_NO_MEM;
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS erase"); err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "NVS init");
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "event loop");
#ifdef WS_WIFI_STA
    netif = esp_netif_create_default_wifi_sta();
#else
    netif = esp_netif_create_default_wifi_ap();
#endif
    if (!netif) return ESP_ERR_NO_MEM;
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init), TAG, "Wi-Fi init");
    wifi_config_t cfg = {0};
#ifdef WS_WIFI_STA
    snprintf((char *)cfg.sta.ssid, sizeof(cfg.sta.ssid), "%s", CONFIG_WS_STA_SSID);
    snprintf((char *)cfg.sta.password, sizeof(cfg.sta.password), "%s", CONFIG_WS_STA_PASSWORD);
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL), TAG, "Wi-Fi handler");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL), TAG, "IP handler");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "STA mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &cfg), TAG, "STA config");
#else
    memcpy(cfg.ap.ssid, WS_AP_SSID, sizeof(WS_AP_SSID));
    memcpy(cfg.ap.password, WS_AP_PASS, sizeof(WS_AP_PASS));
    cfg.ap.ssid_len = strlen(WS_AP_SSID);
    cfg.ap.max_connection = 4;
    cfg.ap.channel = 1;
    cfg.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), TAG, "AP mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &cfg), TAG, "AP config");
    ESP_LOGI(TAG, "Connect to %s, open http://192.168.4.1", WS_AP_SSID);
#endif
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "Wi-Fi start");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "Wi-Fi sleep");
    httpd_config_t http = HTTPD_DEFAULT_CONFIG();
    http.max_uri_handlers = 16;
    http.stack_size = 8192;
    ESP_RETURN_ON_ERROR(httpd_start(&server, &http), TAG, "HTTP start");
    const char *routes[] = {"/", "/RTC_Event", "/getRateConfig", "/RS485SetBaudRate", "/RS485SetConfig", "/RS485Send",
        "/getRS485Data", "/RS232SetBaudRate", "/RS232SetConfig", "/RS232Send", "/getRS232Data", "/NewEvent",
        "/SetRtcTime", "/getTimeAndEvent", "/DeleteEvent"};
    for (unsigned i = 0; i < sizeof(routes)/sizeof(routes[0]); i++) {
        httpd_uri_t uri = {.uri=routes[i], .method=HTTP_GET, .handler=request_handler};
        ESP_RETURN_ON_ERROR(httpd_register_uri_handler(server, &uri), TAG, "HTTP route");
    }
    return ESP_OK;
}

esp_err_t bsp_web_start_event_task(void)
{
    return xTaskCreate(event_task, "rtc_events", 4096, NULL, 3, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
