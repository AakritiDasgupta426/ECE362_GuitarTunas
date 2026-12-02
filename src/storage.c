#include "storage.h"
#include "ff.h"
#include "sd_card.h"
#include "hw_config.h"
#include <string.h>
static uint8_t file_data[4096];
static FATFS filesystem;
TargetStatus storage_load_targets(uint8_t notes[6]) {
    if (!sd_init_driver()) return TARGETS_INIT_ERROR;
    sd_card_t *card = sd_get_by_num(0);
    if (!card) return TARGETS_INIT_ERROR;
    // Unmounting FatFs does not reset the driver's cached medium state. Each
    // explicit load must initialize the currently inserted card from scratch.
    // This runs single-threaded with no open files or concurrent SD access.
    card->state.m_Status |= STA_NOINIT;
    if (f_mount(&filesystem, "0:", 1) != FR_OK) {
        f_mount(NULL, "0:", 0);
        return TARGETS_MOUNT_ERROR;
    }
    FIL file;
    FRESULT opened = f_open(&file, "0:/TUNING.MID", FA_READ);
    TargetStatus status = TARGETS_OK;
    uint8_t parsed[6];
    if (opened != FR_OK) {
        status = opened == FR_NO_FILE || opened == FR_NO_PATH ? TARGETS_MISSING : TARGETS_READ_ERROR;
    } else {
        FSIZE_t size = f_size(&file);
        if (size > sizeof file_data) status = TARGETS_TOO_LARGE;
        else {
            UINT received = 0;
            if (f_read(&file, file_data, (UINT)size, &received) != FR_OK || received != size) status = TARGETS_READ_ERROR;
            else if (!midi_targets(file_data, received, parsed)) status = TARGETS_INVALID;
        }
        if (f_close(&file) != FR_OK) status = TARGETS_READ_ERROR;
    }
    if (f_mount(NULL, "0:", 0) != FR_OK) status = TARGETS_READ_ERROR;
    if (status == TARGETS_OK) memcpy(notes, parsed, 6);
    return status;
}
const char *storage_status_text(TargetStatus status) {
    switch (status) {
        case TARGETS_OK: return "SD READY";
        case TARGETS_INIT_ERROR: return "SD INIT ERROR";
        case TARGETS_MOUNT_ERROR: return "SD MOUNT ERROR";
        case TARGETS_MISSING: return "TUNING.MID MISSING";
        case TARGETS_READ_ERROR: return "SD READ ERROR";
        case TARGETS_TOO_LARGE: return "MIDI TOO LARGE";
        case TARGETS_INVALID: return "MIDI INVALID";
    }
    return "SD ERROR";
}
