# LilaBot Print Monitor — Community Edition

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A compact, standalone Wi-Fi print monitor for the Creality Hi Combo, built with an **ESP32-C3 Super Mini** and a 1.28-inch GC9A01 round 240 x 240 SPI TFT.

Firmware: **2.4.9-community**.

- Moonraker print progress, temperatures, filament and bed mesh.
- Clock, regional weather, animated LilaBot face and tilt-switch navigation.
- Local HTTP dashboard, configurable printer name/IP/ports, Wi-Fi provisioning and optional OTA.

## Hardware

| Component | Quantity |
|---|---:|
| ESP32-C3 Super Mini (USB-C, 3.3 V GPIO) | 1 |
| GC9A01(A) 1.28-inch 240 x 240 SPI TFT | 1 |
| Two-terminal mechanical tilt/vibration switch | 1 |
| USB data/power cable | 1 |
| Jumper wires or soldered connections | as needed |

![Wiring schematic](docs/wiring.svg)

| ESP32-C3 GPIO / supply | TFT or switch pin |
|---|---|
| 3V3 | VCC |
| GND | GND |
| GPIO4 | SCL / SCK / CLK |
| GPIO6 | SDA / MOSI / DIN |
| GPIO7 | CS |
| GPIO0 | DC / D-C |
| GPIO1 | RST / RES |
| GPIO5 | Tilt switch terminal A |
| GND | Tilt switch terminal B |

MISO is unused. Connect by GPIO labels, not header order. Display board labels and backlight wiring may vary; see the [hardware guide](docs/HARDWARE.md).

## Getting started

1. Follow the [hardware guide](docs/HARDWARE.md).
2. Install and configure the firmware using the [user guide](docs/USER_GUIDE.md).
## Repository layout

- GC9A01_Lila_Face_Demo/ - Arduino sketch, assets, example configuration
- docs/ - wiring schematic, hardware and user guides
- [Changelog](CHANGELOG.md)

## Privacy and safety

Use trusted local networks only. Do not expose the device's HTTP interfaces to the Internet. Set your own Wi-Fi setup and OTA passwords. Local configuration headers and firmware builds are ignored. This project is unofficial and is not affiliated with, endorsed by, or sponsored by Creality. Manufacturer and product names are used solely for compatibility identification.

## License

Original project source is licensed under the [MIT License](LICENSE). Third-party dependencies retain their own licenses; see [third-party notices](THIRD_PARTY_NOTICES.md).
