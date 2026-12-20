#pragma once
// -----------------------------------------------------------------------------
// A small built-in library of benign demo scripts. These are written to
// storage once, the first time the device boots on a blank filesystem (see
// seedDefaultScripts() in the main sketch), so they're there as soon as you
// flash the firmware - no separate "upload filesystem image" step needed.
// After that first boot you can edit or delete them like any other script;
// they are never re-created once storage has been initialized.
// -----------------------------------------------------------------------------
#include <pgmspace.h>

struct DefaultScript {
  const char *name;     // filename written under the storage root
  const char *content;  // PROGMEM script body
};

static const char DEFAULT_SCRIPT_HELLO[] PROGMEM = R"ducky(REM Opens Notepad on Windows and types a friendly message.
REM Benign demo payload - safe to run on your own test machine.
DEFAULT_DELAY 100
GUI r
DELAY 300
STRINGLN notepad
DELAY 600
STRINGLN Hello from EvilDuck-Open - this is a harmless educational HID demo.
STRINGLN If you did not expect this, unplug the device and ask your IT/security team.
)ducky";

static const char DEFAULT_SCRIPT_BROWSER[] PROGMEM = R"ducky(REM Opens the default browser via the Windows Run dialog.
REM Benign demo payload - navigates to a placeholder URL, replace with your own docs link.
DEFAULT_DELAY 100
GUI r
DELAY 300
STRINGLN https://example.com
)ducky";

static const char DEFAULT_SCRIPT_TOUR[] PROGMEM = R"ducky(REM Feature tour: REM_BLOCK, STRING_DELAY, HOLD/RELEASE, multi-key combos, REPEAT.
REM Benign demo payload - opens Notepad and types a short demo message.
REM_BLOCK
Everything in this block is ignored by the interpreter.
Use REM_BLOCK / END_REM to comment out several lines at once
instead of putting REM in front of every single one.
END_REM
DEFAULT_DELAY 100
GUI r
DELAY 300
STRINGLN notepad
DELAY 600
STRING_DELAY 40
STRING This line is typed slowly, one character at a time.
STRING_DELAY 0
ENTER
HOLD SHIFT
STRING evilduck
RELEASE SHIFT
SPACE
STRINGLN - typed in capitals while Shift was held down.
STRINGLN Demo done.
REPEAT 2
)ducky";

// Edit this table to change what ships on first boot. Keep names
// lowercase/simple; sanitizeName() in the main sketch still normalizes them.
static const DefaultScript DEFAULT_SCRIPTS[] = {
  { "demo_hello_notepad.txt", DEFAULT_SCRIPT_HELLO },
  { "demo_open_browser.txt",  DEFAULT_SCRIPT_BROWSER },
  { "demo_feature_tour.txt",  DEFAULT_SCRIPT_TOUR },
};
static const size_t DEFAULT_SCRIPT_COUNT = sizeof(DEFAULT_SCRIPTS) / sizeof(DEFAULT_SCRIPTS[0]);
