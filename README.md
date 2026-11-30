<div align="center">
  <h1>ESP32-S3-RS485-RS232</h1>
  <p><strong>ESP32-S3 communication board with Wi-Fi, BLE, RS485 and RS232</strong></p>
  <p><strong>English</strong> | <a href="README_ZH.md">简体中文</a></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/actions/workflows/build.yml"><img alt="Build" src="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases/latest"><img alt="Latest Release" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-S3-RS485-RS232"></a>
    <a href="LICENSE"><img alt="License" src="https://img.shields.io/github/license/waveshareteam/ESP32-S3-RS485-RS232"></a>
  </p>
  <p>
    <a href="https://www.waveshare.com/ESP32-S3-RS485-RS232.htm">🛒 Product</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases/latest">📦 Firmware</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="hardware/schematic/ESP32-S3-RS485-RS232.pdf">📖 Documentation</a>
  </p>
  <p><img src="docs/images/ESP32-S3-RS485-RS232.jpg" alt="ESP32-S3-RS485-RS232 开发板" width="500"></p>
</div>


---

## ✨ Overview

The ESP32-S3-RS485-RS232 provides half-duplex RS485, RS232 and a battery-backed real-time clock. The examples show how to exchange serial data and schedule RTC transmissions from a web interface over Wi-Fi.

| Feature | Device / interface |
| --- | --- |
| MCU | ESP32-S3R8 |
| Memory | 16 MB Flash, 8 MB Octal PSRAM |
| Serial interfaces | Half-duplex RS485, RS232 |
| Real-time clock | PCF85063AT (I²C) |

## 📦 Quick Start

If a package is available on [Releases](https://github.com/waveshareteam/ESP32-S3-RS485-RS232/releases), download the example's `*-combined.zip`, extract it and follow the bundled USB flashing instructions. To upload from source, follow the instructions in the example below.

Factory firmware is currently unavailable.

## 🧪 Examples

### ESP-IDF

| Example | Main feature |
| --- | --- |
| [01_WIFI_AP](examples/esp-idf/01_WIFI_AP/) | Creates a Wi-Fi access point and serves the serial and RTC controls |
| [02_WIFI_STA](examples/esp-idf/02_WIFI_STA/) | Joins a Wi-Fi router and serves the serial and RTC controls |

### Arduino

| Example | Main feature |
| --- | --- |
| [01_WIFI_AP](examples/arduino/examples/01_WIFI_AP/) | Creates a Wi-Fi access point and serves the serial and RTC controls |
| [02_WIFI_STA](examples/arduino/examples/02_WIFI_STA/) | Joins a Wi-Fi router and serves the serial and RTC controls |

## 🛠️ Development Environment

| Framework | Version | Examples |
| --- | --- | ---: |
| ESP-IDF | `v5.5.2` | 2 |
| Arduino-ESP32 | `3.2.1` | 2 |

## 📚 Resources

- [Schematic PDF](hardware/schematic/ESP32-S3-RS485-RS232.pdf)
- [ESP32-S3 datasheet](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf)
- [Product page](https://www.waveshare.com/ESP32-S3-RS485-RS232.htm)

## 🤝 Support

- [Waveshare technical support](https://service.waveshare.com/)

## 📄 License

Apache License 2.0. See [LICENSE](LICENSE).
