#pragma once
#include <stdbool.h>
#include <stddef.h>
#define STA_NOINIT 0x01
typedef struct { struct { unsigned m_Status; } state; } sd_card_t;
bool sd_init_driver(void);
