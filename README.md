# LilaBot Print Monitor — Community Edition

[![LilaBot software: MIT](https://img.shields.io/badge/LilaBot-MIT-yellow.svg)](LICENSES/MIT.txt) [![MokiTor design: CC BY-NC-SA 4.0](https://img.shields.io/badge/MokiTor-CC_BY--NC--SA_4.0-green.svg)](hardware/mokitor/LICENSE.md)

A compact, standalone Wi-Fi print monitor for the Creality Hi Combo, built with an **ESP32-C3 Super Mini** and a 1.28-inch GC9A01 round 240 x 240 SPI TFT.

Firmware: **2.4.9-community**.

- Moonraker print progress, temperatures, filament and bed mesh.
- Clock, regional weather, animated LilaBot face and tilt-switch navigation.
- Local HTTP dashboard, configurable printer name/IP/ports, Wi-Fi provisioning and optional OTA.

## MokiTor V4 enclosure

**MokiTor — Your 3D Printing Monitor** · *Works with LilaBot software.*

![MokiTor V4 CAD-based visualization](docs/mokitor/images/mokitor-v4-front.png)

MokiTor is the 60 mm, two-piece magnetic enclosure for LilaBot. The white bezel and green/white shell are separate printable parts. The rear opening accepts the ESP32-C3's onboard USB-C connector. The revised V4 lower shell uses a single bottom-mounted support tongue instead of side guide rails: center the board on the tongue, align USB-C, and secure it with suitable nonconductive adhesive.

- [Assembly guide](docs/mokitor/ASSEMBLY.md)
- [Complete bill of materials (BOM) and shopping links](docs/mokitor/BOM.md)
- [MokiTor on Creality Cloud](https://www.crealitycloud.com/model-detail/mokitor-desktop-3d-printer-monitoring?profileId=6b2975b78a169936de22b8a5)
- [V4 printable STL files](hardware/mokitor/v4/) (three individual parts and combined STL)
- [Three-plate 3MF project](hardware/mokitor/v4/MokiTorv4.3mf)
- Editable CAD: [Fusion 360 (.f3d)](hardware/mokitor/v4/MokiTorv4.f3d) | [STEP (.step)](hardware/mokitor/v4/MokiTorv4.step)
- [Product and CAD illustrations](docs/mokitor/images/)
- [Commercial license (selling printed or assembled MokiTor units)](COMMERCIAL-LICENSING.md)

**Prototype:** the earlier V4 enclosure has been printed and shown operating. This updated mounting tongue revision has not yet been physically fit-tested. The product image is a CAD-derived visualization with an illustrative LilaBot display, not a photo.

## Hardware

| Component | Quantity |
|---|---:|
| ESP32-C3 Super Mini (USB-C, 3.3 V GPIO) | 1 |
| GC9A01(A) 1.28-inch 240 x 240 SPI TFT | 1 |
| Two-terminal mechanical tilt/vibration switch | 1 (optional) |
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

**LilaBot Community software:** [MIT](LICENSES/MIT.txt). **MokiTor original enclosure design, assembly guide and product illustrations:** [CC BY-NC-SA 4.0](hardware/mokitor/LICENSE.md) for noncommercial use. Selling products based on the protected MokiTor design requires a [separate paid commercial license](COMMERCIAL-LICENSING.md). See the [repository license scope](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.md).
