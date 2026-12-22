#include "duckyscript.h"
#include <USBHIDKeyboard.h>  // Provides the ESP32 USB HID keycode constants used below.
#include "config.h"   // for DEFAULT_KEY_DELAY_MS

// --- helpers -----------------------------------------------------------

static String upperFirstWord(const String &line, String *rest) {
  int sp = line.indexOf(' ');
  if (sp < 0) {
    if (rest) *rest = "";
    String w = line;
    w.toUpperCase();
    return w;
  }
  String w = line.substring(0, sp);
  w.toUpperCase();
  if (rest) *rest = line.substring(sp + 1);
  return w;
}

// Recognizes a modifier keyword (CTRL/CONTROL, SHIFT, ALT, GUI/WINDOWS) and
// returns its USB HID modifier keycode, or 0 if upperWord isn't one.
// upperWord must already be upper-cased by the caller.
static int modifierKeycodeForWord(const String &upperWord) {
  if (upperWord == "CTRL" || upperWord == "CONTROL") return KEY_LEFT_CTRL;
  if (upperWord == "SHIFT")                          return KEY_LEFT_SHIFT;
  if (upperWord == "ALT")                             return KEY_LEFT_ALT;
  if (upperWord == "GUI" || upperWord == "WINDOWS")   return KEY_LEFT_GUI;
  return 0;
}

int DuckyScript::keycodeForName(const String &nameIn) {
  String orig = nameIn;
  orig.trim();
  String name = orig;
  name.toUpperCase();
  if (name == "ENTER")           return KEY_RETURN;
  if (name == "TAB")             return KEY_TAB;
  if (name == "ESC" || name == "ESCAPE") return KEY_ESC;
  if (name == "SPACE")           return ' ';
  if (name == "BACKSPACE")       return KEY_BACKSPACE;
  if (name == "DELETE")          return KEY_DELETE;
  if (name == "CAPSLOCK")        return KEY_CAPS_LOCK;
  if (name == "UP" || name == "UPARROW")       return KEY_UP_ARROW;
  if (name == "DOWN" || name == "DOWNARROW")   return KEY_DOWN_ARROW;
  if (name == "LEFT" || name == "LEFTARROW")   return KEY_LEFT_ARROW;
  if (name == "RIGHT" || name == "RIGHTARROW") return KEY_RIGHT_ARROW;
  if (name == "HOME")            return KEY_HOME;
  if (name == "END")             return KEY_END;
  if (name == "PAGEUP")          return KEY_PAGE_UP;
  if (name == "PAGEDOWN")        return KEY_PAGE_DOWN;
  if (name == "F1") return KEY_F1;
  if (name == "F2") return KEY_F2;
  if (name == "F3") return KEY_F3;
  if (name == "F4") return KEY_F4;
  if (name == "F5") return KEY_F5;
  if (name == "F6") return KEY_F6;
  if (name == "F7") return KEY_F7;
  if (name == "F8") return KEY_F8;
  if (name == "F9") return KEY_F9;
  if (name == "F10") return KEY_F10;
  if (name == "F11") return KEY_F11;
  if (name == "F12") return KEY_F12;
  // A modifier keyword used on its own, e.g. as the target of HOLD/RELEASE.
  int modKey = modifierKeycodeForWord(name);
  if (modKey) return modKey;
  // Single printable character, e.g. "r" in "GUI r".
  // Use the ORIGINAL case: an uppercase 'R' would add Shift.
  if (orig.length() == 1) return orig[0];
  return -1;
}

void DuckyScript::interruptibleDelay(uint32_t ms) {
  uint32_t start = millis();
  while (!aborted() && (millis() - start) < ms) {
    uint32_t remaining = ms - (millis() - start);
    delay(remaining > 20 ? 20 : remaining);
  }
}

void DuckyScript::pressCombo(const std::vector<int> &modifiers, int key) {
  for (int m : modifiers) {
    if (m > 0) _sink.press(m);
  }
  if (key > 0) _sink.press(key);
  delay(20);
  _sink.releaseAll();
}

// Shared handler for GUI/WINDOWS, CTRL/CONTROL, ALT and SHIFT. Supports any
// number of modifiers chained before the final key, e.g.:
//   GUI r             -> Win+R
//   CTRL SHIFT ESC    -> Ctrl+Shift+Esc (Task Manager)
//   CTRL ALT DELETE   -> Ctrl+Alt+Delete
//   ALT SHIFT         -> Alt+Shift held and released, with no extra key
bool DuckyScript::execModifierCombo(const String &firstCmd, const String &argIn) {
  std::vector<int> mods;
  mods.push_back(modifierKeycodeForWord(firstCmd));

  String keyToken;   // original case preserved, e.g. "r" stays lowercase
  bool haveKey = false;

  String remaining = argIn;
  remaining.trim();
  while (remaining.length() > 0) {
    int sp = remaining.indexOf(' ');
    String token = (sp < 0) ? remaining : remaining.substring(0, sp);
    remaining = (sp < 0) ? "" : remaining.substring(sp + 1);
    remaining.trim();
    token.trim();
    if (token.length() == 0) continue;

    String upperToken = token;
    upperToken.toUpperCase();
    int modKey = modifierKeycodeForWord(upperToken);
    if (modKey != 0) {
      mods.push_back(modKey);
    } else if (!haveKey) {
      keyToken = token;
      haveKey = true;
    } else {
      _lastError = "Too many keys in modifier combo: " + argIn;
      return false;
    }
  }

  int k = haveKey ? keycodeForName(keyToken) : -1;
  if (haveKey && k == -1) {
    _lastError = "Unknown key in modifier combo: " + keyToken;
    return false;
  }
  pressCombo(mods, k);
  return true;
}

// Types text one character at a time with a delay between keystrokes when
// STRING_DELAY/STRINGDELAY has been set; otherwise falls back to the fast
// whole-string print() path (no per-character delay).
void DuckyScript::typeString(const String &text) {
  if (_stringDelayMs == 0) {
    _sink.print(text);
    return;
  }
  for (size_t i = 0; i < text.length(); i++) {
    if (aborted()) return;
    _sink.write((uint8_t) text[i]);  // press() + release() for one character
    interruptibleDelay(_stringDelayMs);
  }
}

bool DuckyScript::execCommand(const String &cmdIn, const String &argIn) {
  String cmd = cmdIn;
  String arg = argIn;
  arg.trim();

  if (cmd == "REM") {
    return true;  // comment, no-op
  }
  if (cmd == "DEFAULT_DELAY" || cmd == "DEFAULTDELAY") {
    _defaultDelayMs = (uint32_t) arg.toInt();
    return true;
  }
  if (cmd == "STRING_DELAY" || cmd == "STRINGDELAY") {
    _stringDelayMs = (uint32_t) arg.toInt();
    return true;
  }
  if (cmd == "DELAY") {
    interruptibleDelay((uint32_t) arg.toInt());
    return true;
  }
  if (cmd == "STRING") {
    typeString(arg);
    if (_defaultDelayMs) delay(_defaultDelayMs);
    return true;
  }
  if (cmd == "STRINGLN") {
    typeString(arg);
    _sink.press(KEY_RETURN);
    delay(10);
    _sink.releaseAll();
    if (_defaultDelayMs) delay(_defaultDelayMs);
    return true;
  }
  if (cmd == "ENTER")     { pressCombo({}, KEY_RETURN);     return true; }
  if (cmd == "TAB")       { pressCombo({}, KEY_TAB);        return true; }
  if (cmd == "ESC" || cmd == "ESCAPE") { pressCombo({}, KEY_ESC); return true; }
  if (cmd == "SPACE")     { pressCombo({}, ' ');             return true; }
  if (cmd == "BACKSPACE") { pressCombo({}, KEY_BACKSPACE);  return true; }
  if (cmd == "DELETE")    { pressCombo({}, KEY_DELETE);     return true; }
  if (cmd == "CAPSLOCK")  { pressCombo({}, KEY_CAPS_LOCK);  return true; }
  if (cmd == "UP")        { pressCombo({}, KEY_UP_ARROW);    return true; }
  if (cmd == "DOWN")      { pressCombo({}, KEY_DOWN_ARROW);  return true; }
  if (cmd == "LEFT")      { pressCombo({}, KEY_LEFT_ARROW);  return true; }
  if (cmd == "RIGHT")     { pressCombo({}, KEY_RIGHT_ARROW); return true; }
  if (cmd == "HOME")      { pressCombo({}, KEY_HOME);        return true; }
  if (cmd == "END")       { pressCombo({}, KEY_END);         return true; }
  if (cmd == "PAGEUP")    { pressCombo({}, KEY_PAGE_UP);     return true; }
  if (cmd == "PAGEDOWN")  { pressCombo({}, KEY_PAGE_DOWN);   return true; }
  if (cmd == "F1")  { pressCombo({}, KEY_F1);  return true; }
  if (cmd == "F2")  { pressCombo({}, KEY_F2);  return true; }
  if (cmd == "F3")  { pressCombo({}, KEY_F3);  return true; }
  if (cmd == "F4")  { pressCombo({}, KEY_F4);  return true; }
  if (cmd == "F5")  { pressCombo({}, KEY_F5);  return true; }
  if (cmd == "F6")  { pressCombo({}, KEY_F6);  return true; }
  if (cmd == "F7")  { pressCombo({}, KEY_F7);  return true; }
  if (cmd == "F8")  { pressCombo({}, KEY_F8);  return true; }
  if (cmd == "F9")  { pressCombo({}, KEY_F9);  return true; }
  if (cmd == "F10") { pressCombo({}, KEY_F10); return true; }
  if (cmd == "F11") { pressCombo({}, KEY_F11); return true; }
  if (cmd == "F12") { pressCombo({}, KEY_F12); return true; }

  if (cmd == "GUI" || cmd == "WINDOWS" || cmd == "CTRL" || cmd == "CONTROL" ||
      cmd == "ALT"  || cmd == "SHIFT") {
    return execModifierCombo(cmd, arg);
  }

  // HOLD/RELEASE press or release a single key or modifier WITHOUT an
  // automatic releaseAll(), so several can be combined across lines, e.g.:
  //   HOLD SHIFT
  //   STRING hello
  //   RELEASE SHIFT
  // Anything still held is released automatically when the script ends
  // (run() always calls releaseAll()), so a forgotten RELEASE can't leave
  // the target's keyboard stuck.
  // The active KeySink's print()/write() methods manage Shift per character for
  // any text that itself needs it (an uppercase letter, a symbol). Typing
  // such a character under a manual HOLD SHIFT releases Shift again right
  // after that one character - so HOLD SHIFT only behaves as expected for
  // STRING text made of characters that don't already need Shift on their
  // own (e.g. lowercase letters, digits).
  if (cmd == "HOLD" || cmd == "RELEASE") {
    if (arg.length() == 0) {
      _lastError = cmd + " needs a key name";
      return false;
    }
    int k = keycodeForName(arg);
    if (k == -1) {
      _lastError = "Unknown key for " + cmd + ": " + arg;
      return false;
    }
    if (cmd == "HOLD") _sink.press(k);
    else               _sink.release(k);
    return true;
  }

  if (cmd == "REPEAT") {
    int n = arg.toInt();
    for (int i = 0; i < n; i++) {
      // REPEAT's iterations don't pass back through run()'s per-line loop,
      // so a long/undelayed REPEAT needs its own abort check to stay
      // stoppable. run() classifies the resulting failure as STOPPED vs
      // ERROR by re-checking aborted() itself.
      if (aborted()) return false;
      if (!execLine(_lastCommandLine)) return false;
    }
    return true;
  }

  _lastError = "Unknown command: " + cmd;
  return false;
}

bool DuckyScript::execLine(const String &rawLine) {
  String line = rawLine;
  line.trim();
  if (line.length() == 0) return true;

  String rest;
  String cmd = upperFirstWord(line, &rest);

  // REPEAT refers back to the previously *executed* command, so remember
  // every non-REPEAT line before running it.
  if (cmd != "REPEAT") _lastCommandLine = line;

  return execCommand(cmd, rest);
}

bool DuckyScript::run(const String &script) {
  _state = DuckyState::RUNNING;
  _lastError = "";
  _defaultDelayMs = DEFAULT_KEY_DELAY_MS;
  _stringDelayMs = 0;
  _currentLine = 0;
  // Clear any abort request left over from a previous, already-finished
  // run, so a stale "stop" can never cancel the NEXT script before it
  // even starts.
  if (_abortFlag) *_abortFlag = false;

  // Count lines up front so progress can be reported as "line N of M".
  int totalLines = 1;
  for (unsigned int i = 0; i < script.length(); i++) {
    if (script[i] == '\n') totalLines++;
  }
  _totalLines = totalLines;

  // REM_BLOCK / END_REM delimit a multi-line comment: every line between
  // them is skipped verbatim, without needing its own REM prefix.
  bool inRemBlock = false;

  int start = 0;
  int lineNo = 0;
  while (start <= (int) script.length()) {
    lineNo++;
    _currentLine = lineNo;

    // Checked before every line: this is the main way a script gets
    // cancelled. DELAY/STRING_DELAY also return early on abort (see
    // interruptibleDelay) so this check is reached promptly instead of
    // waiting out whatever the script is currently doing.
    if (aborted()) {
      _state = DuckyState::STOPPED;
      _sink.releaseAll();
      return false;
    }

    int nl = script.indexOf('\n', start);
    String line = (nl < 0) ? script.substring(start) : script.substring(start, nl);
    // strip trailing \r for CRLF-saved files
    if (line.endsWith("\r")) line.remove(line.length() - 1);

    String trimmed = line;
    trimmed.trim();
    String upperTrimmed = trimmed;
    upperTrimmed.toUpperCase();

    if (inRemBlock) {
      if (upperTrimmed == "END_REM") inRemBlock = false;
      // every other line inside the block is ignored, blank or not
    } else if (upperTrimmed == "REM_BLOCK") {
      inRemBlock = true;
    } else if (!execLine(line)) {
      _sink.releaseAll();
      // A command (e.g. REPEAT) can also fail because it was aborted
      // mid-way, not because of a real syntax/parse error.
      _state = aborted() ? DuckyState::STOPPED : DuckyState::ERROR;
      return false;
    }

    if (nl < 0) break;
    start = nl + 1;
  }

  _sink.releaseAll();
  _state = DuckyState::DONE;
  return true;
}
