#pragma once
// -----------------------------------------------------------------------------
// A small interpreter for a subset of the well-known "DuckyScript" command set.
// Turns a plain-text script into USB HID keystrokes via a USBHIDKeyboard
// instance. Designed to be easy to read and extend rather than exhaustive.
// -----------------------------------------------------------------------------
#include <Arduino.h>
#include <USBHIDKeyboard.h>
#include <vector>

enum class DuckyState {
  IDLE,
  RUNNING,
  DONE,
  ERROR
};

class DuckyScript {
 public:
  explicit DuckyScript(USBHIDKeyboard &kbd) : _kbd(kbd) {}

  // Runs a full script synchronously (blocking). For short-to-medium
  // payloads this is simplest; the web server is polled again afterwards.
  // Returns true on success, false if a line could not be parsed.
  bool run(const String &script);

  DuckyState state() const { return _state; }
  String lastError() const { return _lastError; }

 private:
  USBHIDKeyboard &_kbd;
  DuckyState _state = DuckyState::IDLE;
  String _lastError;
  uint32_t _defaultDelayMs = 0;   // DEFAULT_DELAY: pause after every command
  uint32_t _stringDelayMs = 0;    // STRING_DELAY: pause between characters while typing
  String _lastCommandLine;  // for REPEAT

  bool execLine(const String &rawLine);
  bool execCommand(const String &cmd, const String &arg);
  bool execModifierCombo(const String &firstCmd, const String &arg);
  int  keycodeForName(const String &name);   // maps a key name to a USB HID keycode / ASCII
  void pressCombo(const std::vector<int> &modifiers, int key);
  void typeString(const String &text);
};
