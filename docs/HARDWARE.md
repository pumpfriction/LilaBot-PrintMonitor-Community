# Hardware and pin mapping

Target board: ESP32-C3 Super Mini (not the larger ESP32 DevKit). Use the GPIO markings on your particular board. Super Mini clones may vary in silkscreen and header layout, so the schematic is a logical wiring diagram, not a physical PCB footprint.

![Logical wiring diagram](wiring.svg)

| Signal | ESP32-C3 Super Mini | GC9A01 module | Notes |
|---|---|---|---|
| Power | 3V3 | VCC | Use 3.3 V for this module |
| Ground | GND | GND | Common ground |
| SPI clock | GPIO4 | SCL/SCK | 24 MHz configured |
| SPI data | GPIO6 | SDA/MOSI | SPI, not I2C |
| Chip select | GPIO7 | CS | Active low |
| Data/command | GPIO0 | DC | Do not swap with CS |
| Reset | GPIO1 | RST/RES | Dedicated reset |
| Switch | GPIO5 | - | Internal pull-up; other terminal to GND |
| MISO | Not used | - | No connection |

The actual sketch uses the Adafruit constructor with argument order SPI instance, DC, CS, RST:

    Adafruit_GC9A01A display(&SPI, 0, 7, 1);
    SPI.begin(4, -1, 6, 7);
    display.begin(24000000);
    pinMode(5, INPUT_PULLUP);

For modules exposing BL/BLK separately, consult that particular module's specifications before wiring it. Some modules have the backlight permanently connected. The firmware does not drive a separate backlight pin. Do not apply 5 V to the TFT signals or the ESP32-C3 GPIOs. Power the board through USB-C; disconnect power before changing wires.

The two-terminal mechanical tilt/vibration switch is not polarized. It closes GPIO5 to ground; internal pull-up biases the input when open. Do not substitute an active 5 V sensor module without verifying its output voltage.

### Troubleshooting

- Backlight but no image: check DC versus CS, MOSI/SCK, reset and common ground.
- USB port missing: use a data-capable USB cable and another port; inspect Device Manager. If needed, hold BOOT, press/release RESET, then release BOOT to enter download mode.
- False tilt: check solder joints and switch mounting; the firmware includes edge/debounce handling.

### References

- [Adafruit GC9A01A constructor API](https://adafruit.github.io/Adafruit_GC9A01A/html/class_adafruit___g_c9_a01_a.html)
- [Espressif Arduino SPI API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/spi.html)
- [Espressif USB CDC flashing guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html)
