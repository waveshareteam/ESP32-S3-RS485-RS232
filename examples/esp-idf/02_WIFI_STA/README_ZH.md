# 02_WIFI_STA

[English](README.md)

## 功能

连接 Wi-Fi 路由器，通过网页收发 RS485 和 RS232 数据，并通过 RTC 配置 RS485 定时发送。

## 硬件需求

ESP32-S3-RS485-RS232、USB 数据线、用于访问网页的手机或电脑。串口收发需要对应接口的外接设备。

## 怎么运行

先在 `components/esp_bsp/bsp_common.h` 中的 `WS_STA_SSID` 和 `WS_STA_PASS` 填写路由器的 Wi-Fi 参数。

在 ESP-IDF v5.5.2 环境中打开本示例目录，连接开发板的 USB 端口后运行。

```bash
idf.py set-target esp32s3 build flash monitor
```

## 预期现象

板卡入网后，从 USB 控制台查看分配的 IP 地址，再用连接到同一路由器的设备打开该地址。

## 常见问题

程序会在后台重新连接 Wi-Fi。断网时先用 USB 控制台检查连接状态，重新入网后再访问网页。
