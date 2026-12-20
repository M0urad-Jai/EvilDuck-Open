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

#if USE_SD
  #include <SPI.h>
  #include <SD.h>
  #define FS_IMPL SD
#else
  #include <LittleFS.h>
  #define FS_IMPL LittleFS
#endif

#include "config.h"
#include "duckyscript.h"
#include "web_ui.h"
#include "default_scripts.h"

USBHIDKeyboard   Keyboard;
WebServer        server(80);
DuckyScript      ducky(Keyboard);

#if LED_PIN >= 0
Adafruit_NeoPixel pixel(1, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

bool     armed = false;
String   armSource = "none";
volatile uint8_t ledMode = 0; // 0 ready, 1 running, 2 error, 3 armed
bool     lastButtonReading = HIGH;
uint32_t lastButtonChangeMs = 0;
bool     apHidden = AP_HIDDEN_DEFAULT;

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
      if (!first) json += ",";
      first = false;
      if (n.startsWith("/")) n.remove(0, 1);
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
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleApiList() {
  listPayloads(server);
}

void handleApiLoad() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
  if (!FS_IMPL.exists(path)) { server.send(404, "text/plain", "not found"); return; }
  File f = FS_IMPL.open(path, "r");
  String content = f.readString();
  f.close();
  server.send(200, "text/plain", content);
}

void handleApiDownload() {
  if (!server.hasArg("name")) { server.send(400, "text/plain", "missing name"); return; }
  String path = sanitizeName(server.arg("name"));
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
  FS_IMPL.remove(path);
  server.send(200, "text/plain", "ok");
}

void handleApiArm() {
#if ARM_BUTTON_PIN >= 0
  if (ducky.state() == DuckyState::RUNNING) {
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
  if (ducky.state() == DuckyState::RUNNING) {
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

  if (ducky.state() == DuckyState::RUNNING) {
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
  if (ducky.state() != DuckyState::RUNNING) {
    server.send(409, "text/plain", "no script is running");
    return;
  }
  stopRequested = true;
  server.send(200, "text/plain", "stopping");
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

void handleApiStatus() {
  const char *stateName = "idle";
  switch (ducky.state()) {
    case DuckyState::RUNNING: stateName = "running"; break;
    case DuckyState::DONE:    stateName = armed ? "armed" : "ready"; break;
    case DuckyState::ERROR:   stateName = "error";   break;
    case DuckyState::STOPPED: stateName = "stopped"; break;
    default:                  stateName = armed ? "armed" : "ready";
  }
  uint32_t fsFree = (uint32_t)(FS_IMPL.totalBytes() - FS_IMPL.usedBytes());
  String json = String("{\"state\":\"") + stateName + "\",\"armed\":" + (armed ? "true" : "false") +
                ",\"armSource\":\"" + armSource + "\",\"ssid\":\"" + AP_SSID + "\",\"apHidden\":" +
                (apHidden ? "true" : "false") + ",\"ip\":\"" + WiFi.softAPIP().toString() +
                "\",\"uptime\":" + String((uint32_t)(millis() / 1000)) + ",\"fsFree\":" + String(fsFree) +
                ",\"runningScript\":\"" + runningScriptName + "\",\"currentLine\":" + String(ducky.currentLine()) +
                ",\"totalLines\":" + String(ducky.totalLines()) + "}";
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
  xTaskCreatePinnedToCore(ledTask, "EvilDuckLED", 2048, nullptr, 1, nullptr, 0);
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
  server.on("/api/status", HTTP_GET, handleApiStatus);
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
