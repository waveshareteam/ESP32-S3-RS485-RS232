# 02_WIFI_STA

[简体中文](README_ZH.md)

## What It Does

Joins a Wi-Fi router and serves a web interface for RS485 and RS232 traffic and RTC-scheduled RS485 transmissions.

## Hardware Required

An ESP32-S3-RS485-RS232, a USB data cable and a phone or computer. Connect a device to the corresponding serial interface to test communication.

## How to Run

Set `WS_STA_SSID` and `WS_STA_PASS` in `components/esp_bsp/bsp_common.h` to match your router.

Open this example directory in an ESP-IDF v5.5.2 environment, connect the board over USB and run:

```bash
idf.py set-target esp32s3 build flash monitor
```

## Expected Result

Once the board joins the router, read its assigned IP address from the USB console and open it from a device on the same network.

## Troubleshooting

The example retries Wi-Fi in the background. Check the USB console for connection status and reopen the web page after it reconnects.
