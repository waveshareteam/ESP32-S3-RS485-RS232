#include "bsp_ble.h"
#include "bsp_serial.h"
#include "bsp_web.h"
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "ble";
// NimBLE stores 128-bit UUIDs least-significant byte first.
static const ble_uuid128_t service_uuid = BLE_UUID128_INIT(0x4b,0x91,0x31,0xc3,0xc9,0xc5,0xcc,0x8f,0x9e,0x45,0xb5,0x1f,0x01,0xc2,0xaf,0x4f);
static const ble_uuid128_t rx_uuid = BLE_UUID128_INIT(0xa8,0x26,0x1b,0x36,0x07,0xea,0xf5,0xb7,0x88,0x46,0xe1,0x36,0x3e,0x48,0xb5,0xbe);
static const ble_uuid128_t tx_uuid = BLE_UUID128_INIT(0xa8,0x26,0x1b,0x36,0x07,0xea,0xf5,0xb7,0x88,0x46,0xe1,0x36,0x4a,0x48,0xb5,0xbe);
static uint16_t connection = BLE_HS_CONN_HANDLE_NONE, tx_handle;
static uint8_t own_address_type;
static bool subscribed;
static unsigned ip_repeats;
static char tx_value[16];
static struct ble_npl_callout ip_timer;
typedef struct { uint16_t len; uint8_t data[510]; } serial_command_t;
static QueueHandle_t commands;

static void ip_tick(struct ble_npl_event *event)
{
    if (!ip_repeats || connection == BLE_HS_CONN_HANDLE_NONE) return;
    bsp_web_get_ip(tx_value);
    if (subscribed) {
        struct os_mbuf *value = ble_hs_mbuf_from_flat(tx_value, strlen(tx_value));
        if (value) ble_gatts_notify_custom(connection, tx_handle, value);
    }
    if (--ip_repeats) ble_npl_callout_reset(&ip_timer, ble_npl_time_ms_to_ticks32(100));
}

static int access_characteristic(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
        return os_mbuf_append(ctxt->om, tx_value, strlen(tx_value)) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
    uint8_t raw[512];
    if (len < 2 || len > sizeof(raw)) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    if (ble_hs_mbuf_to_flat(ctxt->om, raw, sizeof(raw), &len)) return BLE_ATT_ERR_UNLIKELY;
    if (raw[0] == 0x0a && raw[1] == 0x0d && len == 2) {
        ip_repeats = 50;
        ble_npl_callout_reset(&ip_timer, 1);
    } else if (raw[0] == 0x0a && raw[1] == 0x0b && len > 2) {
        serial_command_t command = {.len=len-2};
        memcpy(command.data, raw+2, command.len);
        if (xQueueSend(commands, &command, 0) != pdTRUE) return BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return 0;
}

static const struct ble_gatt_svc_def services[] = {
    {.type=BLE_GATT_SVC_TYPE_PRIMARY, .uuid=&service_uuid.u,
     .characteristics=(struct ble_gatt_chr_def[]) {
         {.uuid=&tx_uuid.u, .access_cb=access_characteristic,
          .flags=BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY, .val_handle=&tx_handle},
         {.uuid=&rx_uuid.u, .access_cb=access_characteristic, .flags=BLE_GATT_CHR_F_WRITE},
         {0},
     }},
    {0},
};

static void advertise(void);
static int gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (!event->connect.status) connection = event->connect.conn_handle;
        else advertise();
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        connection = BLE_HS_CONN_HANDLE_NONE;
        subscribed = false; ip_repeats = 0;
        ble_npl_callout_stop(&ip_timer);
        advertise();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == tx_handle) subscribed = event->subscribe.cur_notify;
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        advertise(); break;
    default: break;
    }
    return 0;
}

static void advertise(void)
{
    struct ble_hs_adv_fields fields = {0}, scan = {0};
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.uuids128 = (ble_uuid128_t *)&service_uuid;
    fields.num_uuids128 = 1; fields.uuids128_is_complete = 1;
    const char *name = ble_svc_gap_device_name();
    scan.name = (const uint8_t *)name; scan.name_len = strlen(name); scan.name_is_complete = 1;
    int rc = ble_gap_adv_set_fields(&fields);
    if (!rc) rc = ble_gap_adv_rsp_set_fields(&scan);
    struct ble_gap_adv_params params = {.conn_mode=BLE_GAP_CONN_MODE_UND, .disc_mode=BLE_GAP_DISC_MODE_GEN};
    if (!rc) rc = ble_gap_adv_start(own_address_type, NULL, BLE_HS_FOREVER, &params, gap_event, NULL);
    if (rc) ESP_LOGE(TAG, "Advertising failed: %d", rc);
}

static void on_sync(void)
{
    if (ble_hs_id_infer_auto(0, &own_address_type) == 0) advertise();
}

static void host_task(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void serial_task(void *arg)
{
    serial_command_t command;
    for (;;) {
        if (xQueueReceive(commands, &command, portMAX_DELAY)) {
            esp_err_t err = bsp_serial_send(1, command.data, command.len);
            if (err != ESP_OK) ESP_LOGW(TAG, "RS485 send: %s", esp_err_to_name(err));
        }
    }
}

esp_err_t bsp_ble_init(void)
{
    commands = xQueueCreate(4, sizeof(serial_command_t));
    if (!commands) return ESP_ERR_NO_MEM;
    esp_err_t err = nimble_port_init();
    if (err != ESP_OK) return err;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    if (ble_svc_gap_device_name_set("ESP32-S3-RS485-RS232") ||
        ble_gatts_count_cfg(services) || ble_gatts_add_svcs(services)) return ESP_FAIL;
    ble_hs_cfg.sync_cb = on_sync;
    ble_npl_callout_init(&ip_timer, nimble_port_get_dflt_eventq(), ip_tick, NULL);
    if (xTaskCreate(serial_task, "ble_serial", 3072, NULL, 2, NULL) != pdPASS) return ESP_ERR_NO_MEM;
    nimble_port_freertos_init(host_task);
    return ESP_OK;
}
