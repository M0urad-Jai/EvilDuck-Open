#pragma once
// -----------------------------------------------------------------------------
// EvilDuck-Open — user configuration
// Edit the values below to match your hardware and desired WiFi credentials.
// -----------------------------------------------------------------------------

// ---- WiFi access point (the control panel network) ----
#define AP_SSID         "EvilDuck-Setup"
#define AP_PASSWORD     "change-me-please"   // >= 8 chars required by WiFi spec
#define AP_CHANNEL      6
#define AP_MAX_CLIENTS  2
// If true, the network name isn't broadcast: devices must have it typed in
// manually to connect, rather than picking it from a Wi-Fi scan list.
// Toggleable at runtime too, from the Device card in the web control panel.
#define AP_HIDDEN_DEFAULT false

// ---- Status LED (WS2812 / NeoPixel), also toggleable from the web Settings ----
// Set LED_PIN to -1 to compile out LED support entirely.
#define LED_PIN         48
#define LED_BRIGHTNESS  40   // 0-255, keep modest so it isn't blinding

// ---- Physical arm button (safety interlock), set to -1 to disable ----
// When enabled, a payload will only execute after this button has been
// pressed since the last run (prevents a payload silently re-firing).
#define ARM_BUTTON_PIN  0

// ---- Storage backend ----
// If USE_SD is true, payload scripts are read/written on a microSD card
// wired per docs/WIRING.md. If false, onboard flash (LittleFS) is used
// and no extra hardware is needed.
#define USE_SD          false
#define SD_CS_PIN       10
#define SD_SCK_PIN      12
#define SD_MOSI_PIN     11
#define SD_MISO_PIN     13

// ---- Misc ----
#define SERIAL_BAUD     115200
#define MAX_PAYLOAD_BYTES  16384   // safety cap on script size
#define DEFAULT_KEY_DELAY_MS 0     // default inter-keystroke delay if script doesn't set one
#define KEYBOARD_LAYOUT KeyboardLayout_fr_FR  // shared USB/BLE mapping (French AZERTY)
// 
#define ENABLE_BLE_KEYBOARD true 
#define BLE_DEVICE_NAME "EvilDuck-BT"
