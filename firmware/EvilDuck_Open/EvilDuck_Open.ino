/*
 * EvilDuck-Open
 * Educational open-source USB keystroke-injection ("rubber ducky") firmware
 * for the ESP32-S3, with a WiFi-hosted control panel.
 *
 * See README.md for the full ethical-use disclaimer before using this.
 * Board settings required in Arduino IDE: Tools > USB Mode > "USB-OTG (TinyUSB)"
 */

#include "USB.h"
#include <USBHIDKeyboard.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>

// Load configuration before testing ENABLE_BLE_KEYBOARD.
#include "config.h"

// Switched from ESP32_BLE_Keyboard/BleKeyboard to HijelHID_BLEKeyboard:
// a library written from scratch against the current arduino-esp32 core
// and NimBLE-Arduino, avoiding the KeyReport/KEY_* macro collisions and
// NimBLE v1/v2 API-version mismatches that the old library hit on this
// toolchain. See https://github.com/HijelHub/HijelHID_BLEKeyboard
#if ENABLE_BLE_KEYBOARD
  // USBHIDKeyboard and HijelHID_BLEKeyboard both define KEY_* macros, but
  // their values are different. duckyscript.cpp uses the USB definitions;
  // this file translates those USB codes to BLE HID usages explicitly.
  #undef KEY_LEFT_CTRL
  #undef KEY_LEFT_SHIFT
  #undef KEY_LEFT_ALT
  #undef KEY_LEFT_GUI
  #undef KEY_RIGHT_CTRL
  #undef KEY_RIGHT_SHIFT
  #undef KEY_RIGHT_ALT
  #undef KEY_RIGHT_GUI
  #undef KEY_UP_ARROW
  #undef KEY_DOWN_ARROW
  #undef KEY_LEFT_ARROW
  #undef KEY_RIGHT_ARROW
  #undef KEY_MENU
  #undef KEY_SPACE
  #undef KEY_BACKSPACE
  #undef KEY_TAB
  #undef KEY_RETURN
  #undef KEY_ESC
  #undef KEY_INSERT
  #undef KEY_DELETE
  #undef KEY_PAGE_UP
  #undef KEY_PAGE_DOWN
  #undef KEY_HOME
  #undef KEY_END
  #undef KEY_NUM_LOCK
  #undef KEY_CAPS_LOCK
  #undef KEY_F1
  #undef KEY_F2
  #undef KEY_F3
  #undef KEY_F4
  #undef KEY_F5
  #undef KEY_F6
  #undef KEY_F7
  #undef KEY_F8
  #undef KEY_F9
  #undef KEY_F10
  #undef KEY_F11
  #undef KEY_F12
  #undef KEY_F13
  #undef KEY_F14
  #undef KEY_F15
  #undef KEY_F16
  #undef KEY_F17
  #undef KEY_F18
  #undef KEY_F19
  #undef KEY_F20
  #undef KEY_F21
  #undef KEY_F22
  #undef KEY_F23
  #undef KEY_F24
  #undef KEY_PRINT_SCREEN
  #undef KEY_SCROLL_LOCK
  #undef KEY_PAUSE
  #undef KEY_KP_SLASH
  #undef KEY_KP_ASTERISK
  #undef KEY_KP_MINUS
  #undef KEY_KP_PLUS
  #undef KEY_KP_ENTER
  #undef KEY_KP_1
  #undef KEY_KP_2
  #undef KEY_KP_3
  #undef KEY_KP_4
  #undef KEY_KP_5
  #undef KEY_KP_6
  #undef KEY_KP_7
  #undef KEY_KP_8
  #undef KEY_KP_9
  #undef KEY_KP_0
  #undef KEY_KP_DOT
  #include <HijelHID_BLEKeyboard.h>

  HijelHID_BLEKeyboard bleKeyboard(BLE_DEVICE_NAME, "EvilDuck-Open", 100);
#endif

#if USE_SD
  #include <SPI.h>
  #include <SD.h>
  #define FS_IMPL SD
#else
  #include <LittleFS.h>
  #define FS_IMPL LittleFS
#endif

#include "duckyscript.h"
#include "web_ui.h"
#include "default_scripts.h"

USBHIDKeyboard   Keyboard;
WebServer        server(80);  // web server port

// ---- Runtime keyboard transport selection ----
enum class Transport : uint8_t { USB = 0, BLE = 1 };
static const char *TRANSPORT_FILE = "/.transport";
static const char *LED_SETTING_FILE = "/.led-enabled";
Transport activeTransport = Transport::USB;

class UsbKeySink : public KeySink {
 public:
  void press(uint8_t k) override        { Keyboard.press(k); }
  void release(uint8_t k) override      { Keyboard.release(k); }
  void releaseAll() override           { Keyboard.releaseAll(); }
  void print(const String &s) override { Keyboard.print(s); }
  void write(uint8_t c) override       { Keyboard.write(c); }
};

#if ENABLE_BLE_KEYBOARD
// DuckyScript currently emits the ESP32 USBHIDKeyboard key representation:
// ASCII for printable characters and the special 0x80/0xB0/0xC0 ranges for
// modifiers/navigation/function keys. BLE HID expects USB HID Usage IDs instead.
// Translate at this boundary so the interpreter and USB path stay unchanged.
class BleKeySink : public KeySink {
 public:
  void press(uint8_t usbCode) override {
    if (!bleKeyboard.isConnected() || usbCode == 0) return;
    for (uint8_t i = 0; i < heldCount; ++i) if (heldOriginal[i] == usbCode) return;
    if (heldCount >= 6) return;

    uint8_t bleCode = 0;
    uint8_t modifiers = 0;
    if (!translateUsbKey(usbCode, bleCode, modifiers) || bleCode == 0) return;

    sendBleKey(bleCode, modifiers);
    heldOriginal[heldCount] = usbCode;
    heldBleCode[heldCount] = bleCode;
    heldModifiers[heldCount] = modifiers;
    ++heldCount;
  }

  void release(uint8_t usbCode) override {
    if (!bleKeyboard.isConnected()) { clearHeld(); return; }
    uint8_t index = heldCount;
    for (uint8_t i = 0; i < heldCount; ++i) {
      if (heldOriginal[i] == usbCode) { index = i; break; }
    }
    if (index == heldCount) return;

    for (uint8_t i = index; i + 1 < heldCount; ++i) {
      heldOriginal[i] = heldOriginal[i + 1];
      heldBleCode[i] = heldBleCode[i + 1];
      heldModifiers[i] = heldModifiers[i + 1];
    }
    --heldCount;

    // The supported BLE library versions expose releaseAll(); rebuild the
    // remaining report so this also works with releases that predate release(key).
    bleKeyboard.releaseAll();
    sendHeldKeys();
  }

  void releaseAll() override {
    if (bleKeyboard.isConnected()) bleKeyboard.releaseAll();
    clearHeld();
  }

  void print(const String &s) override {
    if (!bleKeyboard.isConnected()) return;
    for (size_t i = 0; i < s.length(); ++i) write((uint8_t)s[i]);
  }

  void write(uint8_t c) override {
    if (!bleKeyboard.isConnected() || c == '\r') return;
    uint8_t bleCode = 0;
    uint8_t modifiers = 0;
    if (!translateUsbKey(c, bleCode, modifiers) || bleCode == 0) return;

    // Temporarily add this character to the current held-key report, then
    // restore any DuckyScript HOLD keys exactly as they were.
    bleKeyboard.releaseAll();
    sendHeldKeys();
    sendBleKey(bleCode, modifiers);
    delay(25);
    bleKeyboard.releaseAll();
    sendHeldKeys();
  }

 private:
  uint8_t heldOriginal[6] = {0, 0, 0, 0, 0, 0};
  uint8_t heldBleCode[6] = {0, 0, 0, 0, 0, 0};
  uint8_t heldModifiers[6] = {0, 0, 0, 0, 0, 0};
  uint8_t heldCount = 0;

  void clearHeld() {
    for (uint8_t i = 0; i < 6; ++i) {
      heldOriginal[i] = 0;
      heldBleCode[i] = 0;
      heldModifiers[i] = 0;
    }
    heldCount = 0;
  }

  void sendBleKey(uint8_t code, uint8_t modifiers) {
    // Use the one-argument press() API for compatibility with the installed
    // library version. HID modifier usages are 0xE0..0xE7.
    if (modifiers & 0x01) bleKeyboard.press((uint8_t)0xE0); // Left Ctrl
    if (modifiers & 0x02) bleKeyboard.press((uint8_t)0xE1); // Left Shift
    if (modifiers & 0x04) bleKeyboard.press((uint8_t)0xE2); // Left Alt
    if (modifiers & 0x08) bleKeyboard.press((uint8_t)0xE3); // Left GUI
    if (modifiers & 0x10) bleKeyboard.press((uint8_t)0xE4); // Right Ctrl
    if (modifiers & 0x20) bleKeyboard.press((uint8_t)0xE5); // Right Shift
    if (modifiers & 0x40) bleKeyboard.press((uint8_t)0xE6); // Right Alt / AltGr
    if (modifiers & 0x80) bleKeyboard.press((uint8_t)0xE7); // Right GUI
    bleKeyboard.press(code);
  }

  void sendHeldKeys() {
    for (uint8_t i = 0; i < heldCount; ++i)
      sendBleKey(heldBleCode[i], heldModifiers[i]);
  }

  bool translateUsbKey(uint8_t code, uint8_t &bleCode, uint8_t &modifiers) {
    bleCode = 0;
    modifiers = 0;

    // Modifier usages in the USB library are encoded 0x80..0x87; BLE HID
    // uses the actual Keyboard/Keypad page modifier usages 0xE0..0xE7.
    if (code >= 0x80 && code <= 0x87) {
      bleCode = (uint8_t)(0xE0 + (code - 0x80));
      return true;
    }

    // Use the exact same ASCII-to-HID table as the USB sink. The ESP32
    // KeyboardLayout_* tables encode Shift in bit 7 and AltGr in bit 6.
    // This avoids a second, independently configured BLE layout drifting.
    if (code >= 0x20 && code <= 0x7E) {
      uint8_t mapped = KEYBOARD_LAYOUT[code];
      if (mapped & 0x80) { modifiers |= 0x02; mapped &= (uint8_t)~0x80; }
      if (mapped & 0x40) { modifiers |= 0x40; mapped &= (uint8_t)~0x40; }
      // ESP32's ISO-layout tables encode the extra ISO key as 0x32; the
      // actual HID Usage ID for that physical key is 0x64.
      if (mapped == 0x32) mapped = 0x64;
      bleCode = mapped;
      return bleCode != 0;
    }

    // USB Keyboard.write() also accepts the common control characters.
    if (code == '\n') { bleCode = 0x28; return true; }
    if (code == '\t') { bleCode = 0x2B; return true; }
    if (code == 0x08)  { bleCode = 0x2A; return true; }
    if (code == 0x1B)  { bleCode = 0x29; return true; }

    // ESP32 USBHIDKeyboard special-key codes -> standard HID usages.
    switch (code) {
      case 0xB0: bleCode = 0x28; return true; // Enter
      case 0xB1: bleCode = 0x29; return true; // Escape
      case 0xB2: bleCode = 0x2A; return true; // Backspace
      case 0xB3: bleCode = 0x2B; return true; // Tab
      case 0xC1: bleCode = 0x39; return true; // Caps Lock
      case 0xC2: bleCode = 0x3A; return true; // F1
      case 0xC3: bleCode = 0x3B; return true; // F2
      case 0xC4: bleCode = 0x3C; return true; // F3
      case 0xC5: bleCode = 0x3D; return true; // F4
      case 0xC6: bleCode = 0x3E; return true; // F5
      case 0xC7: bleCode = 0x3F; return true; // F6
      case 0xC8: bleCode = 0x40; return true; // F7
      case 0xC9: bleCode = 0x41; return true; // F8
      case 0xCA: bleCode = 0x42; return true; // F9
      case 0xCB: bleCode = 0x43; return true; // F10
      case 0xCC: bleCode = 0x44; return true; // F11
      case 0xCD: bleCode = 0x45; return true; // F12
      case 0xD1: bleCode = 0x49; return true; // Insert
      case 0xD2: bleCode = 0x4A; return true; // Home
      case 0xD3: bleCode = 0x4B; return true; // Page Up
      case 0xD4: bleCode = 0x4C; return true; // Delete
      case 0xD5: bleCode = 0x4D; return true; // End
      case 0xD6: bleCode = 0x4E; return true; // Page Down
      case 0xD7: bleCode = 0x4F; return true; // Right Arrow
      case 0xD8: bleCode = 0x50; return true; // Left Arrow
      case 0xD9: bleCode = 0x51; return true; // Down Arrow
      case 0xDA: bleCode = 0x52; return true; // Up Arrow
      case 0xCE: bleCode = 0x46; return true; // Print Screen
      case 0xCF: bleCode = 0x47; return true; // Scroll Lock
      case 0xD0: bleCode = 0x48; return true; // Pause
      default: return false;
    }
  }
};
#endif

UsbKeySink usbSink;
#if ENABLE_BLE_KEYBOARD
BleKeySink bleSink;
bool bleStarted = false;
#endif

KeySink &currentSink() {
#if ENABLE_BLE_KEYBOARD
  return activeTransport == Transport::BLE ? (KeySink&)bleSink : (KeySink&)usbSink;
#else
  return usbSink;
#endif
}

// The interpreter holds one stable reference; this router resolves the active
// sink for every operation, so runtime transport selection is respected.
class RouterSink : public KeySink {
 public:
  void press(uint8_t k) override        { currentSink().press(k); }
  void release(uint8_t k) override      { currentSink().release(k); }
  void releaseAll() override           { currentSink().releaseAll(); }
  void print(const String &s) override { currentSink().print(s); }
  void write(uint8_t c) override       { currentSink().write(c); }
};
RouterSink routerSink;
DuckyScript ducky(routerSink);

#if LED_PIN >= 0
Adafruit_NeoPixel pixel(1, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

bool     armed = false;
String   armSource = "none";
volatile uint8_t ledMode = 0; // 0 ready, 1 running, 2 error, 3 armed
bool     lastButtonReading = HIGH;
uint32_t lastButtonChangeMs = 0;
bool     apHidden = AP_HIDDEN_DEFAULT;
volatile bool ledEnabled = true;
volatile uint8_t ledPulseColor = 0; // 0 none, 1 magenta (USB), 2 orange (BLE)
volatile uint32_t ledPulseStartedMs = 0;

// --- Script execution task ---
// The interpreter runs in its own FreeRTOS task instead of blocking inside
// the HTTP handler, so the web server keeps answering requests (including
// /api/stop and /api/status) while a script is typing.
volatile bool stopRequested = false;     // polled by DuckyScript::run() via setAbortFlag()
String        pendingScript;             // script text handed to the task
String        runningScriptName = "";    // file name shown while/just after running
TaskHandle_t  duckyTaskHandle = nullptr;

// ---------------------------------------------------------------------------
// LED state engine. A dedicated task keeps the blue running pulse alive while
// the synchronous DuckyScript interpreter is executing.
// ---------------------------------------------------------------------------
void updateLedFromState() {
#if LED_PIN >= 0
  if (!ledEnabled) return;
  if (ducky.state() == DuckyState::RUNNING)      ledMode = 1;
  else if (ducky.state() == DuckyState::ERROR)   ledMode = 2;
  else if (armed)                                ledMode = 3;
  else                                           ledMode = 0;
#endif
}

#if LED_PIN >= 0
void ledTask(void *parameter) {
  uint16_t phase = 0;
  for (;;) {
    uint8_t r = 0, g = 0, b = 0;
    if (!ledEnabled) {
      pixel.setPixelColor(0, 0);
      pixel.show();
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    const uint32_t now = millis();
    const uint8_t pulse = ledPulseColor;
    if (pulse != 0 && (uint32_t)(now - ledPulseStartedMs) < 1000U) {
      const float phase = (float)(now - ledPulseStartedMs) * 0.0062831853f;
      const float wave = (1.0f - cosf(phase)) * 0.5f;
      const uint8_t level = (uint8_t)(12 + wave * 220);
      if (pulse == 1) { r = level; b = (uint8_t)(level * 0.86f); } // USB: magenta
      else { r = level; g = (uint8_t)(level * 0.34f); }          // BLE: orange
    } else {
      if (pulse != 0) ledPulseColor = 0;
      switch (ledMode) {
      case 1: { // pulsing blue while a script is running
        phase = (phase + 7) % 360;
        float wave = (1.0f - cosf(phase * 0.0174533f)) * 0.5f;
        b = (uint8_t)(24 + wave * 210);
        break;
      }
      case 2: r = 220; break;             // red = error
      case 3: r = 220; g = 145; break;    // yellow = armed
      default: g = 190; break;            // green = ready
      }
    }
    pixel.setPixelColor(0, pixel.Color(r, g, b));
    pixel.show();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
#endif

// ---------------------------------------------------------------------------
// Storage helpers (abstracted over LittleFS or SD depending on config.h)
// ---------------------------------------------------------------------------
String sanitizeName(const String &nameIn) {
  String name = nameIn;
  name.replace("..", "");
  name.replace("/", "");
  name.replace("\\", "");
  name.replace("\"", "");
  name.trim();
  if (name.length() == 0) name = "payload.txt";
  return "/" + name;
}

// These files are firmware metadata, not user payloads. Keep them out of all
// script-management endpoints even though they live in the same filesystem.
bool isInternalStoragePath(const String &path) {
  return path == "/.initialized" || path == TRANSPORT_FILE || path == LED_SETTING_FILE;
}

// Writes the built-in demo scripts (see default_scripts.h) the very first
// time storage comes up blank, guarded by a marker file so it only ever
// happens once - editing or deleting a demo later is never undone by a
// reboot or a reflash that doesn't also erase the filesystem.
void seedDefaultScripts() {
  const char *marker = "/.initialized";
  if (FS_IMPL.exists(marker)) return;

  for (size_t i = 0; i < DEFAULT_SCRIPT_COUNT; i++) {
    String path = sanitizeName(DEFAULT_SCRIPTS[i].name);
    if (FS_IMPL.exists(path)) continue;  // don't clobber a same-named user file
    File f = FS_IMPL.open(path, "w");
    if (!f) {
      Serial.printf("Could not seed %s\n", DEFAULT_SCRIPTS[i].name);
      continue;
    }
    f.print(DEFAULT_SCRIPTS[i].content);
    f.close();
  }

  File m = FS_IMPL.open(marker, "w");
  if (m) { m.print("1"); m.close(); }
}

void listPayloads(WebServer &srv) {
  String json = "[";
  bool first = true;
  File root = FS_IMPL.open("/");
  File f = root.openNextFile();
  while (f) {
    String n = String(f.name());
    if (!f.isDirectory()) {
      if (n.startsWith("/")) n.remove(0, 1);
      // Dot-prefixed files are internal/system metadata, never scripts.
      if (n.startsWith(".")) { f = root.openNextFile(); continue; }
      if (!first) json += ",";
      first = false;
      json += "\"" + n + "\"";
    }
    f = root.openNextFile();
  }
  json += "]";
  srv.send(200, "application/json", json);
}

// ---------------------------------------------------------------------------
// Web route handlers
// ---------------------------------------------------------------------------
void handleRoot() {
  // The control panel is embedded in firmware; prevent browsers from keeping
  // an older page whose transport buttons may use obsolete status logic.
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server.sendHeader("Pragma", "no-cache");
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleApiList() {
  listPayloads(server);
}

void handleApiLoad() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
  if (isInternalStoragePath(path)) { server.send(403, "text/plain", "reserved system file"); return; }
  if (!FS_IMPL.exists(path)) { server.send(404, "text/plain", "not found"); return; }
  File f = FS_IMPL.open(path, "r");
  String content = f.readString();
  f.close();
  server.send(200, "text/plain", content);
}

void handleApiDownload() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
  if (isInternalStoragePath(path)) { server.send(403, "text/plain", "reserved system file"); return; }
  if (!FS_IMPL.exists(path)) { server.send(404, "text/plain", "not found"); return; }
  File f = FS_IMPL.open(path, "r");
  String fileNameOnly = path;
  if (fileNameOnly.startsWith("/")) fileNameOnly.remove(0, 1);
  // Content-Disposition makes the browser save this as a real file instead
  // of just displaying it, unlike /api/load (which feeds the in-page editor).
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + fileNameOnly + "\"");
  server.streamFile(f, "text/plain");
  f.close();
}

void handleApiSave() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
  if (isInternalStoragePath(path)) { server.send(403, "text/plain", "reserved system file"); return; }
  String body = server.arg("plain");
  if (body.length() > MAX_PAYLOAD_BYTES) {
    server.send(413, "text/plain", "payload too large");
    return;
  }
  File f = FS_IMPL.open(path, "w");
  if (!f) { server.send(500, "text/plain", "could not open file"); return; }
  f.print(body);
  f.close();
  server.send(200, "text/plain", "ok");
}

void handleApiDelete() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
  if (isInternalStoragePath(path)) { server.send(403, "text/plain", "reserved system file"); return; }
  FS_IMPL.remove(path);
  server.send(200, "text/plain", "ok");
}

void handleApiArm() {
#if ARM_BUTTON_PIN >= 0
  if (duckyTaskHandle != nullptr) {
    server.send(409, "text/plain", "cannot arm while a script is running");
    return;
  }
  armed = true;
  armSource = "web";
  updateLedFromState();
  server.send(200, "text/plain", "armed until explicitly disarmed");
#else
  server.send(409, "text/plain", "arming is disabled in config.h");
#endif
}

void handleApiDisarm() {
  if (duckyTaskHandle != nullptr) {
    server.send(409, "text/plain", "cannot disarm while a script is running");
    return;
  }
  armed = false;
  armSource = "none";
  updateLedFromState();
  server.send(200, "text/plain", "disarmed");
}

// Runs on its own task (see handleApiRun) so the interpreter's blocking
// delay()s never stall server.handleClient() in loop(). Only one of these
// ever runs at a time - handleApiRun() refuses a new /api/run while one is
// already active.
void duckyRunTask(void *parameter) {
  bool ok = ducky.run(pendingScript);
  // Authorization remains latched after execution. Disarm explicitly in the
  // UI or press the physical button only to arm; it never silently re-locks.
  updateLedFromState();
  if (!ok && ducky.state() == DuckyState::ERROR) {
    Serial.printf("Payload error: %s\n", ducky.lastError().c_str());
  } else if (!ok && ducky.state() == DuckyState::STOPPED) {
    Serial.printf("Payload stopped at line %d of %s\n", ducky.currentLine(), runningScriptName.c_str());
  }
  duckyTaskHandle = nullptr;
  vTaskDelete(nullptr);
}

void handleApiRun() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }

#if ARM_BUTTON_PIN >= 0
  if (!armed) {
    server.send(409, "text/plain", "device not armed - arm from the web UI or press the physical arm button");
    return;
  }
#endif

  if (duckyTaskHandle != nullptr) {
    server.send(409, "text/plain", "a script is already running - stop it first");
    return;
  }

  String path = sanitizeName(server.arg("name"));
  if (!FS_IMPL.exists(path)) { server.send(404, "text/plain", "not found"); return; }
  File f = FS_IMPL.open(path, "r");
  pendingScript = f.readString();
  f.close();

  runningScriptName = path.startsWith("/") ? path.substring(1) : path;
  stopRequested = false;

  server.send(200, "text/plain", "running");
#if LED_PIN >= 0
  ledMode = 1; // start pulse before the task takes over
#endif

  xTaskCreatePinnedToCore(duckyRunTask, "DuckyRun", 8192, nullptr, 1, &duckyTaskHandle, 0);
}

void handleApiStop() {
  if (duckyTaskHandle == nullptr) {
    server.send(409, "text/plain", "no script is running");
    return;
  }
  stopRequested = true;
  server.send(200, "text/plain", "stopping");
}

void loadLedSetting() {
  ledEnabled = true;
  if (!FS_IMPL.exists(LED_SETTING_FILE)) return;
  File f = FS_IMPL.open(LED_SETTING_FILE, "r");
  if (!f) return;
  String value = f.readString();
  f.close();
  value.trim();
  ledEnabled = !value.equalsIgnoreCase("off") && value != "0" && !value.equalsIgnoreCase("false");
}

bool saveLedSetting() {
  File f = FS_IMPL.open(LED_SETTING_FILE, "w");
  if (!f) return false;
  size_t written = f.print(ledEnabled ? "on" : "off");
  f.close();
  return written > 0;
}

void handleApiLed() {
  if (!server.hasArg("enabled")) { server.send(400, "text/plain", "missing enabled"); return; }
  String value = server.arg("enabled");
  bool requested = value == "1" || value.equalsIgnoreCase("true") || value.equalsIgnoreCase("on");
  bool previous = ledEnabled;
  ledEnabled = requested;
  if (!saveLedSetting()) {
    ledEnabled = previous;
    server.send(500, "text/plain", "could not save LED setting");
    return;
  }
#if LED_PIN >= 0
  if (!ledEnabled) {
    ledPulseColor = 0;
  } else {
    updateLedFromState();
  }
#endif
  server.send(200, "text/plain", ledEnabled ? "on" : "off");
}

void handleApiWifiHidden() {
  if (!server.hasArg("hidden")) { server.send(400, "text/plain", "missing hidden"); return; }
  String v = server.arg("hidden");
  bool want = v == "1" || v.equalsIgnoreCase("true");
  if (want == apHidden) { server.send(200, "text/plain", apHidden ? "hidden" : "visible"); return; }
  apHidden = want;
  // Re-applies the AP configuration with the new visibility. Stations
  // already associated are not disconnected by this - hiding/showing only
  // changes whether the name appears in a Wi-Fi scan for NEW connections.
  WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, apHidden, AP_MAX_CLIENTS);
  server.send(200, "text/plain", apHidden ? "hidden" : "visible");
}

void loadTransport() {
  activeTransport = Transport::USB;
  if (!FS_IMPL.exists(TRANSPORT_FILE)) return;
  File f = FS_IMPL.open(TRANSPORT_FILE, "r");
  if (!f) return;
  String value = f.readString();
  f.close();
  value.trim();
#if ENABLE_BLE_KEYBOARD
  if (value.equalsIgnoreCase("ble")) activeTransport = Transport::BLE;
#endif
}

bool saveTransport() {
  File f = FS_IMPL.open(TRANSPORT_FILE, "w");
  if (!f) {
    Serial.println("Could not persist keyboard transport");
    return false;
  }
  size_t written = f.print(activeTransport == Transport::BLE ? "ble" : "usb");
  f.close();
  return written > 0;
}

void handleApiTransport() {
#if !ENABLE_BLE_KEYBOARD
  server.send(409, "text/plain", "BLE keyboard disabled in config.h");
  return;
#else
  if (duckyTaskHandle != nullptr) {
    server.send(409, "text/plain", "cannot switch transport while a script is running");
    return;
  }
  String type = server.hasArg("type") ? server.arg("type") : String("");
  type.toLowerCase();
  if (type != "usb" && type != "ble") {
    server.send(400, "text/plain", "type must be 'usb' or 'ble'");
    return;
  }

  // Clear reports before changing destination. USB mode also stops BLE
  // advertising and disconnects an existing Bluetooth host completely.
  usbSink.releaseAll();
  bleSink.releaseAll();
  Transport previousTransport = activeTransport;
  Transport requestedTransport = type == "ble" ? Transport::BLE : Transport::USB;

  if (requestedTransport == Transport::BLE) {
    if (!bleStarted) {
      bleKeyboard.begin();
      bleStarted = true;
    }
  } else if (bleStarted) {
    bleKeyboard.end();
    bleStarted = false;
  }

  activeTransport = requestedTransport;
  if (!saveTransport()) {
    // Restore the previous radio state as well as the persisted selection.
    if (previousTransport == Transport::BLE && !bleStarted) {
      bleKeyboard.begin();
      bleStarted = true;
    } else if (previousTransport == Transport::USB && bleStarted) {
      bleKeyboard.end();
      bleStarted = false;
    }
    activeTransport = previousTransport;
    server.send(500, "text/plain", "could not persist keyboard transport");
    return;
  }
#if LED_PIN >= 0
  if (previousTransport != activeTransport && ledEnabled) {
    ledPulseColor = activeTransport == Transport::BLE ? 2 : 1;
    ledPulseStartedMs = millis();
  }
#endif
  server.send(200, "text/plain", activeTransport == Transport::BLE ? "ble" : "usb");
#endif
}

void handleApiStatus() {
  server.sendHeader("Cache-Control", "no-store");
  const bool scriptRunning = duckyTaskHandle != nullptr;
  const char *stateName = "idle";
  if (scriptRunning) stateName = "running";
  else switch (ducky.state()) {
    // A stale interpreter state must not lock the transport selector after
    // its execution task has ended.
    case DuckyState::RUNNING: stateName = armed ? "armed" : "ready"; break;
    case DuckyState::DONE:    stateName = armed ? "armed" : "ready"; break;
    case DuckyState::ERROR:   stateName = "error";   break;
    case DuckyState::STOPPED: stateName = "stopped"; break;
    default:                  stateName = armed ? "armed" : "ready";
  }
  uint32_t fsFree = (uint32_t)(FS_IMPL.totalBytes() - FS_IMPL.usedBytes());
  String json = String("{\"state\":\"") + stateName + "\",\"running\":" + (scriptRunning ? "true" : "false") +
                ",\"armed\":" + (armed ? "true" : "false") +
                ",\"armSource\":\"" + armSource + "\",\"ssid\":\"" + AP_SSID + "\",\"apHidden\":" +
                (apHidden ? "true" : "false") + ",\"ledEnabled\":" + (ledEnabled ? "true" : "false") + ",\"ip\":\"" + WiFi.softAPIP().toString() +
                "\",\"uptime\":" + String((uint32_t)(millis() / 1000)) + ",\"fsFree\":" + String(fsFree) +
                ",\"runningScript\":\"" + runningScriptName + "\",\"currentLine\":" + String(ducky.currentLine()) +
                ",\"totalLines\":" + String(ducky.totalLines()) +
                ",\"transport\":\"" + (activeTransport == Transport::BLE ? "ble" : "usb") + "\"}";
  server.send(200, "application/json", json);
}

// ---------------------------------------------------------------------------
// Setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);

#if LED_PIN >= 0
  pixel.begin();
  pixel.setBrightness(LED_BRIGHTNESS);
#endif

#if ARM_BUTTON_PIN >= 0
  pinMode(ARM_BUTTON_PIN, INPUT_PULLUP);
#endif

  // --- USB HID ---
  // Keyboard.begin() must run BEFORE USB.begin(): it registers the HID
  // interface in the USB descriptor. Calling USB.begin() first finalizes
  // enumeration with no HID interface present, so the host never sees a
  // keyboard. (This was the actual bug - not the physical port.)
  Keyboard.begin(KEYBOARD_LAYOUT);
  USB.begin();

  // Lets DuckyScript::run() be cancelled mid-script from handleApiStop(),
  // which runs in a different task than the interpreter itself.
  ducky.setAbortFlag(&stopRequested);

  // --- Storage ---
#if USE_SD
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SD init failed - check wiring/config.h");
  }
#else
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
  }
#endif
  seedDefaultScripts();
  loadTransport();
  loadLedSetting();

#if LED_PIN >= 0
  xTaskCreatePinnedToCore(ledTask, "EvilDuckLED", 2048, nullptr, 1, nullptr, 0);
#endif

#if ENABLE_BLE_KEYBOARD
  // BLE is intentionally not started in USB mode. This keeps the Bluetooth
  // keyboard endpoint invisible and frees the radio until BLE is selected.
  if (activeTransport == Transport::BLE) {
    bleKeyboard.begin();
    bleStarted = true;
  }
#endif

  // --- WiFi access point ---
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, apHidden, AP_MAX_CLIENTS);
  Serial.printf("AP '%s' started (%s), control panel at http://%s/\n",
                AP_SSID, apHidden ? "hidden" : "visible", WiFi.softAPIP().toString().c_str());

  // --- Web routes ---
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/list", HTTP_GET, handleApiList);
  server.on("/api/load", HTTP_GET, handleApiLoad);
  server.on("/api/download", HTTP_GET, handleApiDownload);
  server.on("/api/save", HTTP_POST, handleApiSave);
  server.on("/api/delete", HTTP_POST, handleApiDelete);
  server.on("/api/run", HTTP_POST, handleApiRun);
  server.on("/api/stop", HTTP_POST, handleApiStop);
  server.on("/api/arm", HTTP_POST, handleApiArm);
  server.on("/api/disarm", HTTP_POST, handleApiDisarm);
  server.on("/api/wifi/hidden", HTTP_POST, handleApiWifiHidden);
  server.on("/api/led", HTTP_POST, handleApiLed);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/transport", HTTP_POST, handleApiTransport);
  server.begin();

  updateLedFromState();
}

void loop() {
  server.handleClient();

#if ARM_BUTTON_PIN >= 0
  bool reading = digitalRead(ARM_BUTTON_PIN);
  uint32_t now = millis();
  if (reading != lastButtonReading && (now - lastButtonChangeMs) > 30) {  // debounce
    lastButtonChangeMs = now;
    lastButtonReading = reading;
    if (reading == LOW) {  // pressed (active-low, INPUT_PULLUP)
      armed = true;
      armSource = "physical";
      updateLedFromState();
    }
  }
#endif
}

