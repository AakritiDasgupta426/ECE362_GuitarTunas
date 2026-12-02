#pragma once
#include "logic.h"
#include "ui.h"
void lcd_init(void);
void lcd_meter(Pitch pitch, float target);
void lcd_screen(const Screen *screen);
