#pragma once
#include "logic.h"
typedef enum {
    TARGETS_OK, TARGETS_INIT_ERROR, TARGETS_MOUNT_ERROR, TARGETS_MISSING,
    TARGETS_READ_ERROR, TARGETS_TOO_LARGE, TARGETS_INVALID
} TargetStatus;
// Only replaces notes when the entire bounded file, parse and close succeed.
TargetStatus storage_load_targets(uint8_t notes[6]);
const char *storage_status_text(TargetStatus status);
