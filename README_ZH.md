<div align="center">
  <h1>ESP32-S3-RS485-RS232</h1>
  <p><strong>基于 ESP32-S3 的 Wi-Fi、BLE、RS485 和 RS232 通信板</strong></p>
  <p><a href="README.md">English</a> | <strong>简体中文</strong></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/actions/workflows/build.yml"><img alt="构建" src="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-S3-RS485-RS232"></a>
    <a href="LICENSE"><img alt="许可证" src="https://img.shields.io/github/license/waveshareteam/ESP32-S3-RS485-RS232"></a>
  </p>
  <p>
    <a href="https://www.waveshare.net/shop/ESP32-S3-RS485-RS232.htm">🛒 产品</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases/latest">📦 固件</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="hardware/schematic/ESP32-S3-RS485-RS232.pdf">📖 文档</a>
  </p>
  <p><img src="docs/images/ESP32-S3-RS485-RS232.jpg" alt="ESP32-S3-RS485-RS232 开发板" width="500"></p>
</div>


---

## ✨ 概述

ESP32-S3-RS485-RS232 提供 RS485 半双工和 RS232 串口，以及带后备供电的实时时钟。示例演示通过 Wi-Fi 网页收发串口数据和配置 RTC 定时发送。

| 功能 | 器件或接口 |
| --- | --- |
| 主控 | ESP32-S3R8 |
| 存储器 | 16 MB Flash，8 MB Octal PSRAM |
| 串口 | RS485 半双工、RS232 |
| 实时时钟 | PCF85063AT（I²C） |

## 📦 快速开始

如果 [Releases](https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases) 中有对应固件，下载所需示例的 `*-combined.zip`，解压后按包内说明通过 USB 烧录。也可以按下方示例说明从源码上传。

出厂固件暂未提供。

## 🧪 示例

### ESP-IDF

| 示例 | 主要功能 |
| --- | --- |
| [01_WIFI_AP](examples/esp-idf/01_WIFI_AP/README_ZH.md) | 创建 Wi-Fi 热点，提供串口和 RTC 控制网页 |
| [02_WIFI_STA](examples/esp-idf/02_WIFI_STA/README_ZH.md) | 连接路由器，提供串口和 RTC 控制网页 |

### Arduino

| 示例 | 主要功能 |
| --- | --- |
| [01_WIFI_AP](examples/arduino/examples/01_WIFI_AP/README_ZH.md) | 创建 Wi-Fi 热点，提供串口和 RTC 控制网页 |
| [02_WIFI_STA](examples/arduino/examples/02_WIFI_STA/README_ZH.md) | 连接路由器，提供串口和 RTC 控制网页 |

## 🛠️ 开发环境

| 开发框架 | 版本 | 示例数 |
| --- | --- | ---: |
| ESP-IDF | `v5.5.2` | 2 |
| Arduino-ESP32 | `3.2.1` | 2 |

## 📚 资料

- [原理图 PDF](hardware/schematic/ESP32-S3-RS485-RS232.pdf)
- [器件数据手册（ESP32-S3）](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf)
- [产品页](https://www.waveshare.com/ESP32-S3-RS485-RS232.htm)

## 🤝 支持

- [微雪技术支持](https://service.waveshare.com/)

## 📄 许可证

Apache License 2.0，详见 [LICENSE](LICENSE)。
