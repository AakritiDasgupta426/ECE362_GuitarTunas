#include "ui.h"
#include <math.h>
#include <stdio.h>
void ui_format(Screen *screen, unsigned string, unsigned note, Pitch pitch,
               bool sensor_enabled, bool captured, bool stopped,
               bool sd_targets, const char *sd_status) {
    static const char *names[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    snprintf(screen->lines[0], 29, "STRING %u  %s%d", string, names[note % 12], (int)(note / 12) - 1);
    snprintf(screen->lines[1], 29, "TARGET %.2f HZ", note_hz(note));
    float error = cents_error(pitch.hz, note_hz(note));
    if (pitch.valid && isfinite(error)) {
        snprintf(screen->lines[2], 29, "HEARD %.2f HZ", pitch.hz);
        snprintf(screen->lines[3], 29, "%s %.1f CENTS", fabsf(error) <= 5 ? "IN TUNE" : error < 0 ? "FLAT" : "SHARP", error);
    } else {
        snprintf(screen->lines[2], 29, "HEARD -- HZ");
        snprintf(screen->lines[3], 29, "%s", stopped ? "MONITORING STOPPED" : !sensor_enabled ? "SENSOR DISABLED" : !captured ? "CAPTURE TIMEOUT" : "NO RELIABLE SIGNAL");
    }
    snprintf(screen->lines[4], 29, "%s", sd_targets ? "TARGETS: SD CACHE" : "TARGETS: STANDARD");
    snprintf(screen->lines[5], 29, "%s", sd_status);
    snprintf(screen->lines[6], 29, "%s", stopped ? "STOPPED - MOTOR DISABLED" : "MONITOR - MOTOR DISABLED");
    snprintf(screen->lines[7], 29, "1-6 STRING L SD S START ! STOP");
}
