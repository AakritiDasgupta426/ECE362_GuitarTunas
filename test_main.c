#include "test_mode.h"
#include "board_config.h"
#include <stdio.h>

int main(void) {
    test_init();

    while (true) {
        int cmd = getchar();
        switch (cmd) {
            case 't': test_loop(TEST_ADC); break;
            case 's': test_loop(TEST_SERVO); break;
            case 'l': test_loop(TEST_LCD); break;
            case 'd': test_loop(TEST_SD); break;
            case 'f': test_loop(TEST_FULL); break;
            case 'h':
                printf("\n=== GUITAR TUNAS TEST MODE ===\n");
                printf("Commands:\n");
                printf("  t - Test ADC (pluck string)\n");
                printf("  s - Servo test (CW/CCW/STOP)\n");
                printf("  l - LCD test (draw patterns)\n");
                printf("  d - SD card test (load MIDI)\n");
                printf("  f - Full integration test\n");
                printf("  h - Show this help\n\n");
                break;
            default: break;
        }
    }
}
