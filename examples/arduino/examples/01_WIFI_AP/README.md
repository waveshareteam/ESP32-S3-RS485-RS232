# 01_WIFI_AP

[简体中文](README_ZH.md)

## What It Does

Creates a Wi-Fi access point and serves a web interface for RS485 and RS232 traffic and RTC-scheduled RS485 transmissions.

## Hardware Required

An ESP32-S3-RS485-RS232, a USB data cable and a phone or computer. Connect a device to the corresponding serial interface to test communication.

## How to Run

Install Arduino-ESP32 3.2.1 and select **ESP32S3 Dev Module** with **16MB** Flash Size, **16M Flash (3MB APP/9.9MB FATFS)** Partition Scheme and USB CDC On Boot **Enabled**. Select the board's USB port, upload `01_WIFI_AP.ino` and open the serial monitor at 115200.

## Expected Result

Join the `ESP32-S3-RS485-RS232` hotspot using the example password `waveshare`, then open `http://192.168.4.1` for the serial and RTC controls.

## Troubleshooting

If serial communication fails, check the interface and the remote device settings. Both interfaces default to 9600 baud, 8N1.
