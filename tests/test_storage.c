#include "storage.h"
#include "ff.h"
#include "hw_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(value) do { if (!(value)) { fprintf(stderr, "storage line %d\n", __LINE__); exit(1); } } while (0)
static const uint8_t midi[] = {'M','T','h','d',0,0,0,6,0,0,0,1,0,96,'M','T','r','k',0,0,0,23,
    0,0x90,40,64,0,45,64,0,50,64,0,55,64,0,59,64,0,64,64,0,255,47,0};
static int failure, closes, unmounts;
static sd_card_t card;
static bool driver_initialized;
static unsigned inserted_card = 1, initialized_card;
static uint8_t first_note = 40;
bool sd_init_driver(void) {
    if (failure == 1) return false;
    if (!driver_initialized) {
        card.state.m_Status = STA_NOINIT;
        driver_initialized = true;
    }
    return true;
}
sd_card_t *sd_get_by_num(size_t number) { return number == 0 ? &card : NULL; }
FRESULT f_mount(FATFS *filesystem, const char *path, unsigned immediate) {
    CHECK(!strcmp(path, "0:"));
    if (!filesystem) { ++unmounts; return failure == 9 ? FR_DISK_ERR : FR_OK; }
    CHECK(immediate == 1);
    if (failure == 2 || inserted_card == 0) return FR_DISK_ERR;
    // Model the real driver's shortcut when medium initialization is cached.
    if (card.state.m_Status & STA_NOINIT) {
        initialized_card = inserted_card;
        card.state.m_Status &= ~STA_NOINIT;
    }
    return initialized_card == inserted_card ? FR_OK : FR_DISK_ERR;
}
FRESULT f_open(FIL *file, const char *path, unsigned mode) {
    CHECK(!strcmp(path, "0:/TUNING.MID") && mode == FA_READ);
    file->size = failure == 4 ? 4097 : sizeof midi;
    return failure == 3 ? FR_NO_FILE : FR_OK;
}
FRESULT f_read(FIL *file, void *data, UINT length, UINT *received) {
    (void)file;
    CHECK(length == sizeof midi);
    memcpy(data, midi, length);
    ((uint8_t *)data)[24] = first_note;
    if (failure == 7) ((uint8_t *)data)[0] = 0;
    *received = failure == 6 ? length - 1 : length;
    return failure == 5 ? FR_DISK_ERR : FR_OK;
}
FRESULT f_close(FIL *file) { (void)file; ++closes; return failure == 8 ? FR_DISK_ERR : FR_OK; }
int main(void) {
    uint8_t notes[6] = {1,2,3,4,5,6};
    CHECK(storage_load_targets(notes) == TARGETS_OK);
    CHECK(notes[0] == 40 && notes[5] == 64 && closes == 1 && unmounts == 1);
    const TargetStatus expected[] = {TARGETS_OK,TARGETS_INIT_ERROR,TARGETS_MOUNT_ERROR,
        TARGETS_MISSING,TARGETS_TOO_LARGE,TARGETS_READ_ERROR,TARGETS_READ_ERROR,
        TARGETS_INVALID,TARGETS_READ_ERROR,TARGETS_READ_ERROR};
    for (failure = 1; failure <= 9; ++failure) {
        const uint8_t before[6] = {10,11,12,13,14,15};
        memcpy(notes, before, 6); closes = unmounts = 0;
        CHECK(storage_load_targets(notes) == expected[failure]);
        CHECK(!memcmp(notes, before, 6));
        CHECK(closes == (failure >= 4));
        CHECK(unmounts == (failure != 1));
    }
    // Swap cards without restarting the driver. Replacement must reinitialize.
    failure = 0;
    inserted_card = 2; first_note = 43;
    CHECK(storage_load_targets(notes) == TARGETS_OK && notes[0] == 43);
    CHECK(initialized_card == 2 && driver_initialized);
    inserted_card = 0;
    uint8_t saved[6]; memcpy(saved, notes, 6);
    CHECK(storage_load_targets(notes) == TARGETS_MOUNT_ERROR);
    CHECK(!memcmp(saved, notes, 6));
    inserted_card = 3; first_note = 45;
    CHECK(storage_load_targets(notes) == TARGETS_OK && notes[0] == 45);
    CHECK(initialized_card == 3);
    puts("Storage adapter tests passed; FatFs and hardware are mocked.");
}
