#include "ui.h"
#include <stdlib.h>
#include <string.h>
#define CHECK(value) do { if (!(value)) abort(); } while (0)
int main(void) {
    Screen screen;
    ui_format(&screen, 5, 45, (Pitch){108, .99f, true}, true, true, false, true, "SD READY");
    CHECK(strstr(screen.lines[0], "A2") && strstr(screen.lines[3], "FLAT"));
    CHECK(strstr(screen.lines[4], "SD CACHE"));
    ui_format(&screen, 5, 45, (Pitch){112, .99f, true}, true, true, false, false, "SD MOUNT ERROR");
    CHECK(strstr(screen.lines[3], "SHARP") && strstr(screen.lines[5], "MOUNT ERROR"));
    ui_format(&screen, 5, 45, (Pitch){110, .99f, true}, true, true, false, true, "SD READY");
    CHECK(strstr(screen.lines[3], "IN TUNE"));
    ui_format(&screen, 6, 40, (Pitch){0}, false, false, true, false, "TUNING.MID MISSING");
    CHECK(strstr(screen.lines[3], "MONITORING STOPPED") && strstr(screen.lines[6], "STOPPED"));
    CHECK(strstr(screen.lines[4], "STANDARD"));
    ui_format(&screen, 6, 40, (Pitch){0}, false, false, false, false, "SD READY");
    CHECK(strstr(screen.lines[3], "SENSOR DISABLED"));
    ui_format(&screen, 6, 40, (Pitch){0}, true, false, false, false, "MIDI INVALID");
    CHECK(strstr(screen.lines[3], "TIMEOUT"));
    ui_format(&screen, 6, 40, (Pitch){0}, true, true, false, false, "SD READY");
    CHECK(strstr(screen.lines[3], "NO RELIABLE SIGNAL"));
}
