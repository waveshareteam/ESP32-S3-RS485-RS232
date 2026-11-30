# 02_WIFI_STA

[English](README.md)

## 功能

连接 Wi-Fi 路由器，通过网页收发 RS485 和 RS232 数据，并通过 RTC 配置 RS485 定时发送。

## 硬件需求

ESP32-S3-RS485-RS232、USB 数据线、用于访问网页的手机或电脑。串口收发需要对应接口的外接设备。

## 怎么运行

先在 `WS_Information.h` 中的 `STASSID` 和 `STAPSK` 填写路由器的 Wi-Fi 参数。

安装 Arduino-ESP32 3.2.1，选择 **ESP32S3 Dev Module**，设置 Flash Size 为 **16MB**、Partition Scheme 为 **16M Flash (3MB APP/9.9MB FATFS)**、USB CDC On Boot 为 **Enabled**。选择板卡对应的 USB 端口并上传 `02_WIFI_STA.ino`，以 115200 打开串口监视器。

## 预期现象

板卡入网后，从 USB 控制台查看分配的 IP 地址，再用连接到同一路由器的设备打开该地址。

## 常见问题

路由器无法连接时，程序会反复尝试，网页服务要等到入网后才启动。
