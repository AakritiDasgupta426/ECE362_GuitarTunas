#ifndef TUNAS_BOARD_H
#define TUNAS_BOARD_H
// Custom QFN-80 RP2350B; do not use a Pico 2 (RP2350A) pin definition.
// pico_cmake_set PICO_PLATFORM=rp2350
#define PICO_RP2350A 0
#define PICO_STACK_SIZE 0x2000
#define PICO_XOSC_STARTUP_DELAY_MULTIPLIER 64
// TODO: Confirm crystal, flash model, capacity and boot settings with schematic.
#define PICO_FLASH_SIZE_BYTES (2 * 1024 * 1024)
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1
#endif
