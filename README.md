# EvilDuck-Open

An open-source, educational **USB keystroke-injection ("rubber ducky") platform** for the
**ESP32-S3**, controlled over its own WiFi access point. Built for learning how USB HID
devices, DuckyScript-style automation, and BadUSB-class tools actually work under the hood.

Conceptually similar in spirit to projects like [Hak5's USB Rubber Ducky](https://hak5.org/),
[SpacehuhN's WiFiDuck](https://github.com/spacehuhn/WiFiDuck), and
[cifertech's EvilDuck](https://github.com/cifertech/EvilDuck) (which inspired this write-up) —
this repository is an independent, from-scratch implementation meant as a teaching project,
not a copy of any of them.

---

## ⚠️ Read this before you build or use it

**This project is for education, authorized penetration testing, and your own hardware/IT
automation only.**

- Only plug this into computers **you own**, or that you have **explicit, documented
  authorization** to test (e.g. a signed pentest engagement, your own lab machines).
- Plugging a keystroke-injection device into someone else's computer without permission is
  illegal in most countries (unauthorized computer access / wiretapping / computer misuse
  statutes), even if "it's just a demo."
- Treat any payload script with the same care as a live exploit: review it before running it,
  keep it out of production environments, and don't leave the device lying around configured
  to auto-run something.
- The author(s) of this repository are not responsible for misuse. By using this code you
  agree you're doing so lawfully and at your own risk.
- This repo intentionally ships **only benign demo payloads** (open Notepad, open a browser
  tab). It does not include and will not include ready-made attack payloads (credential
  harvesters, malware droppers, defense-disabling scripts, reverse shells, etc.). Writing
  those is outside the scope of this project — use the included interpreter to write your
  own, authorized test payloads instead.

---

## What it does

| Feature | Description |
|---|---|
| **USB HID keystroke injection** | The ESP32-S3's native USB peripheral (via TinyUSB) emulates a standard USB keyboard, so the target machine sees "just a keyboard." |
| **DuckyScript-style interpreter** | A small on-device parser understands a subset of the well-known DuckyScript command set (`STRING`, `DELAY`, `GUI`, `CTRL`, `ALT`, `ENTER`, arrow keys, `REPEAT`, etc). |
| **WiFi control panel** | On boot the board starts its own WiFi access point and a small web UI (no app, no internet needed) for uploading, editing, selecting, and triggering payload scripts. |
| **Persistent payload storage** | Scripts are stored in onboard flash (LittleFS) or optionally on an SD card, as plain `.txt` files. A small library of benign demo scripts is written automatically the first time storage comes up blank - no separate filesystem-image upload needed (see `default_scripts.h`). |
| **Status LED** | A single addressable WS2812 LED shows state (idle / armed / running / error) in different colors. It can be disabled from Settings and the choice persists across reboots. Switching to USB HID briefly pulses magenta; switching to Bluetooth HID briefly pulses orange. |
| **Optional arm switch** | A physical button (recommended) must be pressed before any payload executes, as a safety interlock against accidental/unauthorized triggering. |
| **Stoppable, non-blocking execution** | Scripts run on their own task, so the web UI stays responsive mid-script: it shows the running script and current line live, and a **Stop** button cancels it within a line or two. |
| **Hideable WiFi network** | The control-panel SSID can be hidden from normal WiFi scans, toggleable from the Device card or at compile time in `config.h`. |

---

## Hardware

- An ESP32-S3 board **with native USB** broken out (e.g. ESP32-S3-DevKitC-1, ESP32-S3-DevKitM-1,
  or any S3 board whose silk screen labels the USB port "USB" / "COM/USB" and supports
  `USB OTG` mode — not a board that only has USB-to-serial via CP2102/CH340).
- 1x WS2812 / WS2812B / SK6812 addressable RGB LED (optional but recommended for status).
- 1x momentary push button (optional, strongly recommended — see "arm switch" above).
- Optional: microSD card + SPI breakout, if you want SD storage instead of/alongside LittleFS.

See [`docs/WIRING.md`](docs/WIRING.md) for pinout and wiring notes.

---

## Firmware setup (Arduino IDE)

1. Install the **esp32 board package** (≥ 2.0.x) via Boards Manager.
2. Install libraries via Library Manager:
   - `Adafruit NeoPixel`
3. Board settings under **Tools**:
   - **Board:** your specific ESP32-S3 board
   - **USB Mode:** `USB-OTG (TinyUSB)` — this is required for native USB HID to work
   - **USB CDC On Boot:** `Enabled` (useful for Serial debug over the same port) or `Disabled`
     if you want the port to look like nothing but a keyboard
4. Open `firmware/EvilDuck_Open/EvilDuck_Open.ino`.
5. Edit `config.h`:
   - Set `AP_SSID` / `AP_PASSWORD` for the control-panel WiFi network.
   - Set `ARM_BUTTON_PIN`, `LED_PIN`, and `USE_SD` to match your wiring.
   - Set `AP_HIDDEN_DEFAULT` to `true` if you want the network name hidden from WiFi scans
     by default (this can also be toggled later from the web panel).
   - The status LED can be switched off at runtime in **Settings → Status LED**; this is
     stored on the device and survives reboots. To remove LED support at compile time, set
     `LED_PIN` to `-1`.
6. Flash it. The first boot on blank storage writes a small library of demo scripts
   (`default_scripts.h`) so there's something to try immediately - no separate filesystem-image
   upload step required. Editing or deleting them later is never undone by a reboot or reflash.

## Using it

1. Power the board from a USB port (it will enumerate as a keyboard — nothing happens yet).
2. From your phone/laptop, connect to the WiFi network named by `AP_SSID`.
3. Browse to `http://192.168.4.1/`.
4. Upload or write a payload script, select it, then deliberately arm the device using the
   physical switch or the **Arm from web** control. Arming remains latched across script runs
   until you explicitly select **Disarm** in the web panel.
5. Watch the status LED: green = ready/disarmed, pulsing blue = running, red = error,
   yellow = armed. A transport change pulses magenta for USB HID or orange for Bluetooth HID
   for one second. The LED can be disabled from Settings; its setting persists across reboots.
6. While a script is running, a "Running now" card appears showing the script name, the
   current line out of the total, and a progress bar - live, updated a few times a second.
   A **Stop** button there (and in place of Run on the Scripts tab) cancels the script within
   a line or two; anything still held down is released automatically.

The web arm control sets the firmware interlock state; it does not electrically actuate the
physical GPIO switch. Keep the access-point credentials private: anyone connected to the AP
can reach the control API in this build.

## Supported DuckyScript-style commands

```
REM <comment>              Comment, ignored
REM_BLOCK ... END_REM       Multi-line comment; every line in between is ignored
DEFAULT_DELAY <ms>         Delay applied after every subsequent command (alias: DEFAULTDELAY)
STRING_DELAY <ms>          Delay between characters while typing STRING/STRINGLN (alias: STRINGDELAY)
DELAY <ms>                 One-off pause
STRING <text>              Types the given text literally
STRINGLN <text>            Types the text, then presses Enter
ENTER / TAB / ESC / SPACE / BACKSPACE / DELETE / CAPSLOCK
UP / DOWN / LEFT / RIGHT / HOME / END / PAGEUP / PAGEDOWN
F1 ... F12                 Function keys, usable standalone or in a combo below
GUI [combo...] [key]  (aka WINDOWS)
CTRL [combo...] [key]      (aka CONTROL)
ALT [combo...] [key]
SHIFT [combo...] [key]     Any number of modifiers before the final key, e.g.
                           CTRL SHIFT ESC, CTRL ALT DELETE, or ALT SHIFT alone
HOLD <key>                 Presses and holds a key/modifier without releasing it
RELEASE <key>              Releases a key/modifier held by HOLD
REPEAT <n>                 Repeats the previous command n extra times
```

**HOLD SHIFT caveat:** this behaves as expected for `STRING` text made only of characters
that don't already need Shift on their own (lowercase letters, digits). Typing a character
that does need Shift (an uppercase letter, a symbol) releases Shift again right after that
one character, because the underlying keyboard library manages Shift per character for
those. See `demo_feature_tour.txt` (shipped by default) for a working example.

A running script can be cancelled mid-execution with the **Stop** button (shown in place of
Run while something is running, and in the "Running now" dashboard card). Anything still
held down (from `HOLD`, or mid-combo) is released automatically when a script stops, ends,
or errors out.

Scripts can also be uploaded from, or downloaded to, your computer as plain
`.txt` files from the **Scripts** tab of the web control panel (Upload /
Download buttons next to Save), in addition to editing them in the built-in
browser editor. A small library of demo scripts (including a tour of the
features above) is written to storage automatically the first time it boots
on blank flash - see `default_scripts.h` to change what ships.

Example payload (`payloads/demo_hello_notepad.txt`):

```
REM Opens Notepad on Windows and types a friendly message
DEFAULT_DELAY 100
GUI r
DELAY 300
STRINGLN notepad
DELAY 600
STRINGLN Hello from EvilDuck-Open - an educational HID demo.
```

---

## Project layout

```
EvilDuck-Open/
├── firmware/EvilDuck_Open/
│   ├── EvilDuck_Open.ino   # setup/loop, WiFi AP, web server glue
│   ├── config.h            # user-editable pins, SSID, feature flags
│   ├── duckyscript.h/.cpp  # the script parser + HID keystroke engine
│   └── web_ui.h            # the control-panel HTML/CSS/JS (served from flash)
├── payloads/                # benign example scripts only
├── docs/WIRING.md
├── LICENSE
└── README.md
```

## License

MIT — see [`LICENSE`](LICENSE). Use it, fork it, build on it — responsibly and legally.

## Credits / prior art

- [Hak5 USB Rubber Ducky](https://hak5.org/) — popularized the DuckyScript concept.
- [SpacehuhN/WiFiDuck](https://github.com/spacehuhn/WiFiDuck) — ESP8266+ATmega WiFi-controlled
  rubber ducky that this general class of device is based on.
- [cifertech/EvilDuck](https://github.com/cifertech/EvilDuck) — single-chip ESP32-S3 evolution
  of the same idea; this repo is an independent reimplementation inspired by its feature list,
  not a copy of its source.
