#pragma once
enum { CONTROL_NEXT = 1, CONTROL_START = 2, CONTROL_STOP = 4 };
void controls_init(void);
unsigned controls_take_events(void);
