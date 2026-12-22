#pragma once
// -----------------------------------------------------------------------------
// A small interpreter for a subset of the well-known "DuckyScript" command set.
// Turns a plain-text script into keystrokes through a transport-agnostic
// sink. Designed to be easy to read and extend rather than exhaustive.
// -----------------------------------------------------------------------------
#include <Arduino.h>
#include <vector>

enum class DuckyState {
  IDLE,
  RUNNING,
  DONE,
  ERROR,
  STOPPED   // run() was cancelled mid-script via the abort flag (see setAbortFlag)
};

// Transport-agnostic keystroke interface. Concrete USB and BLE implementations
// are provided by the main firmware sketch.
class KeySink {
 public:
  virtual ~KeySink() {}
  virtual void press(uint8_t k) = 0;
  virtual void release(uint8_t k) = 0;
  virtual void releaseAll() = 0;
  virtual void print(const String &s) = 0;
  virtual void write(uint8_t c) = 0;
};

class DuckyScript {
 public:
  explicit DuckyScript(KeySink &sink) : _sink(sink) {}

  // Points run() at a flag it should poll to cancel mid-script. Typically
  // wired to a single global set by an HTTP "stop" handler running in
  // another task; run() clears it again at the start of every script, so a
  // stale request from a previous run can never cancel the next one.
  void setAbortFlag(volatile bool *flag) { _abortFlag = flag; }

  // Runs a full script. Interruptible: if the abort flag becomes true, the
  // interpreter stops within one line (or within ~20ms if mid-DELAY/STRING).
  // Returns true on success, false on a parse error OR a cancellation -
  // use state() to tell the two apart (ERROR vs STOPPED).
  bool run(const String &script);

  DuckyState state() const { return _state; }
  String lastError() const { return _lastError; }
  int currentLine() const { return _currentLine; }   // 1-based; valid while/after a run
  int totalLines() const { return _totalLines; }

 private:
  KeySink &_sink;
  DuckyState _state = DuckyState::IDLE;
  String _lastError;
  uint32_t _defaultDelayMs = 0;   // DEFAULT_DELAY: pause after every command
  uint32_t _stringDelayMs = 0;    // STRING_DELAY: pause between characters while typing
  String _lastCommandLine;  // for REPEAT
  volatile bool *_abortFlag = nullptr;
  volatile int _currentLine = 0;
  volatile int _totalLines = 0;

  bool execLine(const String &rawLine);
  bool execCommand(const String &cmd, const String &arg);
  bool execModifierCombo(const String &firstCmd, const String &arg);
  int  keycodeForName(const String &name);   // maps a key name to a USB HID keycode / ASCII
  void pressCombo(const std::vector<int> &modifiers, int key);
  void typeString(const String &text);
  bool aborted() const { return _abortFlag && *_abortFlag; }
  void interruptibleDelay(uint32_t ms);  // like delay(), but returns early once aborted() is true
};
