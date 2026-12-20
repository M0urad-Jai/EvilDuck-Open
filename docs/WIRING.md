# Wiring

Minimum build only needs the ESP32-S3 board itself (native USB does the keystroke injection).
Everything below is optional but recommended.

## Status LED (WS2812 / NeoPixel)

| LED pin | ESP32-S3 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | `LED_PIN` in `config.h` (default `GPIO18` — change to match your board) |

Add a ~300-500Ω resistor in series with DIN if you have one handy; not strictly required for
a single pixel over a short wire.

## Arm button (safety interlock)

| Button pin | ESP32-S3 pin |
|---|---|
| Leg 1 | `ARM_BUTTON_PIN` in `config.h` (default `GPIO0` — avoid boot-strapping pins if your board uses them for flashing) |
| Leg 2 | GND |

Configured as `INPUT_PULLUP`; a press pulls the pin low. Pick a GPIO that isn't needed for
flashing/boot mode on your specific board (check your board's pinout diagram).

## Optional microSD card (SPI)

| SD pin | ESP32-S3 pin (default, override in `config.h`) |
|---|---|
| CS | GPIO10 |
| SCK | GPIO12 |
| MOSI | GPIO11 |
| MISO | GPIO13 |
| VCC | 3V3 |
| GND | GND |

If you don't wire an SD card, leave `USE_SD false` in `config.h` and payloads are stored in
onboard flash (LittleFS) instead — no extra hardware needed.

## USB

Connect the ESP32-S3's **native USB** port (not a secondary USB-UART bridge port, if your
board has both) to the target computer. This is the port that must be set to `USB-OTG
(TinyUSB)` mode in the Arduino IDE Tools menu for HID keyboard emulation to work.
