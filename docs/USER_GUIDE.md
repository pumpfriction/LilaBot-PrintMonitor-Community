# LilaBot Print Monitor - User guide

## 1. Install firmware

Use Arduino IDE 2.x or Arduino CLI, Espressif Arduino-ESP32 board package (4.0.0 was used for this firmware), and install Adafruit GC9A01A, Adafruit GFX Library, Adafruit BusIO, and ArduinoJson from Library Manager.

Open GC9A01_Lila_Face_Demo/GC9A01_Lila_Face_Demo.ino. Copy LocalConfig.example.h to LocalConfig.h and OtaKey.example.h to OtaKey.h in the sketch folder. Edit both local copies: printer IP, setup AP password and OTA password. Use unique passwords. Do not commit the files.

Board settings:

| Setting | Value |
|---|---|
| Board | ESP32C3 Dev Module |
| USB CDC On Boot | Enabled |
| Partition Scheme | Minimal SPIFFS (OTA-capable, min_spiffs) |
| Upload | USB data cable, correct serial port |

CLI compile example from repository root:

    arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs GC9A01_Lila_Face_Demo

Select the corresponding serial port and upload via Arduino IDE. For a missing serial port, see the hardware guide. OTA is optional after the initial flash: use the device's discovered network port and the configured OTA password. USB is preferred for initial recovery and development. Never share binaries built with private credentials.

## 2. Connect Wi-Fi and printer

When not provisioned, connect to the LilaBot-LCD-Setup access point using the password in LocalConfig.h. Open http://192.168.4.1/ and enter the local Wi-Fi SSID and password. Use a trusted 2.4 GHz network. After reconnecting, find the ESP32 IP via the router or serial monitor and open http://DEVICE-IP:81/.

In Printer Settings enter the printer name, IPv4 address and service ports. Defaults for Creality Hi: Moonraker 7125, Fluidd 4408. Save settings; use the service links to verify connectivity. The printer and LilaBot must be reachable on the LAN.

## 3. Day-to-day controls

Use the web panel screen buttons or the tilt switch to navigate. The display can show print status, temperatures, CFS filament, bed mesh, clock/weather, and animated face. Automatic return and wake behavior depend on the current mode. The web panel offers page pinning, splash control and weather region selection.

## 4. Troubleshooting

- Printer offline: verify Moonraker URL, IPv4 and service port.
- No image on TFT: check the wiring guide, especially DC and CS.
- Wi-Fi setup: verify the network uses 2.4 GHz; reconnect to the setup access point if needed.
- OTA updates: use a private, trusted LAN and the unique password configured locally.

The web panel only reads printer state and manages the display; it is not a safety system.
