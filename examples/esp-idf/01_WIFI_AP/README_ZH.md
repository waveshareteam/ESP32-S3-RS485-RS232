# 01_WIFI_AP

[English](README.md)

## 功能

创建 Wi-Fi 热点，通过网页收发 RS485 和 RS232 数据，并通过 RTC 配置 RS485 定时发送。

## 硬件需求

ESP32-S3-RS485-RS232、USB 数据线、用于访问网页的手机或电脑。串口收发需要对应接口的外接设备。

## 怎么运行

在 ESP-IDF v5.5.2 环境中打开本示例目录，连接开发板的 USB 端口后运行。

```bash
idf.py set-target esp32s3 build flash monitor
```

## 预期现象

连接热点 `ESP32-S3-RS485-RS232`（示例密码为 `waveshare`），在浏览器打开 `http://192.168.4.1` 查看串口页面和 RTC 页面。

## 常见问题

串口收发异常时，核对外接设备的接口和通信参数。两个接口默认使用 9600 baud、8N1。
