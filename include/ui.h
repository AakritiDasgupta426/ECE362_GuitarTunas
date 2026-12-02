#pragma once
#include "logic.h"
typedef struct { char lines[8][29]; } Screen;
void ui_format(Screen *screen, unsigned string, unsigned note, Pitch pitch,
               bool sensor_enabled, bool captured, bool stopped,
               bool sd_targets, const char *sd_status);
