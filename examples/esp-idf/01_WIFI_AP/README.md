# 01_WIFI_AP

[简体中文](README_ZH.md)

## What It Does

Creates a Wi-Fi access point and serves a web interface for RS485 and RS232 traffic and RTC-scheduled RS485 transmissions.

## Hardware Required

An ESP32-S3-RS485-RS232, a USB data cable and a phone or computer. Connect a device to the corresponding serial interface to test communication.

## How to Run

Open this example directory in an ESP-IDF v5.5.2 environment, connect the board over USB and run:

```bash
idf.py set-target esp32s3 build flash monitor
```

## Expected Result

Join the `ESP32-S3-RS485-RS232` hotspot using the example password `waveshare`, then open `http://192.168.4.1` for the serial and RTC controls.

## Troubleshooting

If serial communication fails, check the interface and the remote device settings. Both interfaces default to 9600 baud, 8N1.
