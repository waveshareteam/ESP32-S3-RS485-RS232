# 02_WIFI_STA

[简体中文](README_ZH.md)

## What It Does

Joins a Wi-Fi router and serves a web interface for RS485 and RS232 traffic and RTC-scheduled RS485 transmissions.

## Hardware Required

An ESP32-S3-RS485-RS232, a USB data cable and a phone or computer. Connect a device to the corresponding serial interface to test communication.

## How to Run

Set `STASSID` and `STAPSK` in `WS_Information.h` to match your router.

Install Arduino-ESP32 3.2.1 and select **ESP32S3 Dev Module** with **16MB** Flash Size, **16M Flash (3MB APP/9.9MB FATFS)** Partition Scheme and USB CDC On Boot **Enabled**. Select the board's USB port, upload `02_WIFI_STA.ino` and open the serial monitor at 115200.

## Expected Result

Once the board joins the router, read its assigned IP address from the USB console and open it from a device on the same network.

## Troubleshooting

The sketch keeps retrying until it connects to the router. The web server starts after the connection succeeds.
