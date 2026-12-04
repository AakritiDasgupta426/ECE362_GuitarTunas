#pragma once
#include "logic.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    bool active;
    uint32_t burst_start_ms;
    uint32_t burst_duration_ms;
} ServoState;

void servo_init(void);
void servo_command(Movement movement, uint32_t burst_duration_ms);
void servo_update(void);

