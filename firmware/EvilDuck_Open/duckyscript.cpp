#include "duckyscript.h"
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
  // Single printable character, e.g. "r" in "GUI r".
  // Use the ORIGINAL case: an uppercase 'R' would add Shift.
  if (orig.length() == 1) return orig[0];
  return -1;
}

void DuckyScript::pressCombo(std::initializer_list<int> modifiers, int key) {
  for (int m : modifiers) {
    if (m > 0) _kbd.press(m);
  }
  if (key > 0) _kbd.press(key);
  delay(20);
  _kbd.releaseAll();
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
  if (cmd == "DELAY") {
    delay((uint32_t) arg.toInt());
    return true;
  }
  if (cmd == "STRING") {
    _kbd.print(arg);
    if (_defaultDelayMs) delay(_defaultDelayMs);
    return true;
  }
  if (cmd == "STRINGLN") {
    _kbd.print(arg);
    _kbd.press(KEY_RETURN);
    delay(10);
    _kbd.releaseAll();
    if (_defaultDelayMs) delay(_defaultDelayMs);
    return true;
  }
  if (cmd == "ENTER")     { pressCombo({}, KEY_RETURN);     return true; }
  if (cmd == "TAB")       { pressCombo({}, KEY_TAB);        return true; }
  if (cmd == "ESC" || cmd == "ESCAPE") { pressCombo({}, KEY_ESC); return true; }
  if (cmd == "SPACE")     { pressCombo({}, ' ');             return true; }
  if (cmd == "BACKSPACE") { pressCombo({}, KEY_BACKSPACE);  return true; }
  if (cmd == "CAPSLOCK")  { pressCombo({}, KEY_CAPS_LOCK);  return true; }
  if (cmd == "UP")        { pressCombo({}, KEY_UP_ARROW);    return true; }
  if (cmd == "DOWN")      { pressCombo({}, KEY_DOWN_ARROW);  return true; }
  if (cmd == "LEFT")      { pressCombo({}, KEY_LEFT_ARROW);  return true; }
  if (cmd == "RIGHT")     { pressCombo({}, KEY_RIGHT_ARROW); return true; }

  if (cmd == "GUI" || cmd == "WINDOWS") {
    int k = arg.length() ? keycodeForName(arg) : -1;
    pressCombo({KEY_LEFT_GUI}, k);
    return true;
  }
  if (cmd == "CTRL" || cmd == "CONTROL") {
    int k = arg.length() ? keycodeForName(arg) : -1;
    pressCombo({KEY_LEFT_CTRL}, k);
    return true;
  }
  if (cmd == "ALT") {
    int k = arg.length() ? keycodeForName(arg) : -1;
    pressCombo({KEY_LEFT_ALT}, k);
    return true;
  }
  if (cmd == "SHIFT") {
    int k = arg.length() ? keycodeForName(arg) : -1;
    pressCombo({KEY_LEFT_SHIFT}, k);
    return true;
  }
  if (cmd == "REPEAT") {
    int n = arg.toInt();
    for (int i = 0; i < n; i++) {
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

  int start = 0;
  while (start <= (int) script.length()) {
    int nl = script.indexOf('\n', start);
    String line = (nl < 0) ? script.substring(start) : script.substring(start, nl);
    // strip trailing \r for CRLF-saved files
    if (line.endsWith("\r")) line.remove(line.length() - 1);

    if (!execLine(line)) {
      _state = DuckyState::ERROR;
      _kbd.releaseAll();
      return false;
    }
    if (nl < 0) break;
    start = nl + 1;
  }

  _kbd.releaseAll();
  _state = DuckyState::DONE;
  return true;
}
