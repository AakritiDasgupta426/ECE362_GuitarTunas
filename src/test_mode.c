#include "test_mode.h"
#include "board_config.h"
#include "servo.h"
#include "lcd.h"
#include "storage.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include <stdio.h>
#include <math.h>

static uint16_t samples[SAMPLE_COUNT];
static float last_measured_hz = 0;

static bool capture_samples(void) {
    adc_run(false); adc_fifo_drain(); adc_select_input(PIEZO_CHANNEL);
    int channel = dma_claim_unused_channel(true);
    dma_channel_config config = dma_channel_get_default_config(channel);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, false);
    channel_config_set_write_increment(&config, true);
    channel_config_set_dreq(&config, DREQ_ADC);
    dma_channel_configure(channel, &config, samples, &adc_hw->fifo, SAMPLE_COUNT, true);
    adc_run(true);
    absolute_time_t deadline = make_timeout_time_ms(500);
    while (dma_channel_is_busy(channel) && !time_reached(deadline)) tight_loop_contents();
    bool complete = !dma_channel_is_busy(channel);
    adc_run(false);
    if (!complete) dma_channel_abort(channel);
    dma_channel_unclaim(channel); adc_fifo_drain();
    return complete;
}

void test_init(void) {
    stdio_init_all();
    sleep_ms(1000);
    printf("\n=== GUITAR TUNAS TEST MODE ===\n");
    printf("Commands:\n");
    printf("  t - Test ADC (pluck string)\n");
    printf("  s - Servo test (CW/CCW/STOP)\n");
    printf("  l - LCD test (draw patterns)\n");
    printf("  d - SD card test (load MIDI)\n");
    printf("  f - Full integration test\n");
    printf("  h - Show this help\n\n");
}

// lcd_screen caches the previous frame, so the panel must be cleared only once.
static void lcd_ensure_init(void) {
    static bool ready = false;
    if (!ready) { lcd_init(); ready = true; }
}

// Waits while servicing servo burst expiry.
static void servo_wait_ms(uint32_t ms) {
    absolute_time_t end = make_timeout_time_ms(ms);
    while (!time_reached(end)) { servo_update(); sleep_ms(5); }
}

static void test_adc(void) {
    printf("\n--- ADC TEST ---\n");
    printf("Setting up ADC on GPIO 40 (8 kHz, 2048 samples)...\n");
    adc_init();
    adc_gpio_init(PIEZO_PIN);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1);

    printf("Ready. Pluck the string and press any key to capture...\n");
    getchar();

    if (!capture_samples()) {
        printf("ERROR: ADC timeout!\n");
        return;
    }

    printf("Captured! Analyzing...\n");
    Pitch pitch = estimate_pitch(samples, SAMPLE_COUNT, SAMPLE_RATE);

    if (!pitch.valid) {
        uint16_t lo = 4095, hi = 0;
        float mean = 0, energy = 0;
        for (int i = 0; i < SAMPLE_COUNT; ++i) {
            if (samples[i] < lo) lo = samples[i];
            if (samples[i] > hi) hi = samples[i];
            mean += samples[i];
        }
        mean /= SAMPLE_COUNT;
        for (int i = 0; i < SAMPLE_COUNT; ++i) energy += (samples[i] - mean) * (samples[i] - mean);
        float rms = sqrtf(energy / SAMPLE_COUNT);
        printf("Diagnostics: min=%u max=%u mean=%.1f rms=%.1f counts\n", lo, hi, mean, rms);
        if (lo < 8 || hi > 4087) printf("  -> REJECTED: clipping at ADC rail (needs DC bias ~1.65V, lower gain)\n");
        else if (rms < 5.0f) printf("  -> REJECTED: signal too weak (rms < 5 counts)\n");
        else printf("  -> Signal OK but autocorrelation confidence < 0.6 (noisy/decayed/harmonic-rich)\n");
        printf("No valid pitch detected. Check:\n");
        printf("  - Piezo is connected and plucked\n");
        printf("  - Signal amplitude is strong\n");
        printf("  - ADC input is 0-3.3V\n");
        return;
    }

    last_measured_hz = pitch.hz;
    printf("✓ PITCH DETECTED\n");
    printf("  Frequency: %.2f Hz\n", pitch.hz);
    printf("  Confidence: %.3f (need >= 0.6)\n", pitch.confidence);

    uint8_t note = (uint8_t)lroundf(12 * log2f(pitch.hz / 440.0f) + 69);
    printf("  Closest MIDI note: %u\n", note);
}

static void test_servo(void) {
    printf("\n--- SERVO TEST ---\n");
    printf("Initializing PWM on GPIO 45 (50 Hz)...\n");
    servo_init();

    printf("Testing servo bursts (each 500ms, then idle):\n");

    printf("  TIGHTEN (1300 us - CW)...");
    fflush(stdout);
    servo_command(TIGHTEN, 500);
    servo_wait_ms(700);
    printf(" done\n");

    printf("  LOOSEN (1700 us - CCW)...");
    fflush(stdout);
    servo_command(LOOSEN, 500);
    servo_wait_ms(700);
    printf(" done\n");

    servo_command(STOP, 0);
    printf("✓ Check oscilloscope/multimeter on GPIO 45:\n");
    printf("  - Should see ~50 Hz (20 ms period)\n");
    printf("  - Pulse width: 1300 us (tighten), then 1700 us (loosen)\n");
    printf("  - Pulses stop after each 500 ms burst, with a 200 ms idle gap before reversing\n");
}

static void test_lcd(void) {
    printf("\n--- LCD TEST ---\n");
    printf("Initializing SPI1 (LCD on GPIO 10,11,9,12,13)...\n");
    lcd_ensure_init();

    printf("Drawing test patterns...\n");

    Screen test_screen = {0};
    snprintf(test_screen.lines[0], sizeof(test_screen.lines[0]), "LCD TEST");
    snprintf(test_screen.lines[1], sizeof(test_screen.lines[1]), "STRING: 1 E4");
    snprintf(test_screen.lines[2], sizeof(test_screen.lines[2]), "TARGET: 329.63 HZ");
    if (last_measured_hz > 0) snprintf(test_screen.lines[3], sizeof(test_screen.lines[3]), "MEASURED: %.2f HZ", last_measured_hz);
    else snprintf(test_screen.lines[3], sizeof(test_screen.lines[3]), "MEASURED: ---");
    snprintf(test_screen.lines[4], sizeof(test_screen.lines[4]), "STATUS: TEST");

    lcd_screen(&test_screen);
    printf("✓ LCD should display test text\n");
    printf("  Check: contrast, colors, text visible\n");
}

static void test_sd(void) {
    printf("\n--- SD CARD TEST ---\n");
    printf("Initializing SPI0 (SD on GPIO 2,3,0,1)...\n");

    uint8_t targets[6] = {0};
    TargetStatus status = storage_load_targets(targets);

    if (status == TARGETS_OK) {
        printf("✓ SD card loaded! Target notes:\n");
        const char *notes[] = {"E2", "A2", "D3", "G3", "B3", "E4"};
        for (int i = 0; i < 6; i++) {
            float hz = note_hz(targets[i]);
            printf("  String %d (%s): MIDI %u = %.2f Hz\n", 6-i, notes[i], targets[i], hz);
        }
    } else {
        printf("✗ SD ERROR: ");
        printf("%s\n", storage_status_text(status));
    }
}

static void test_full(void) {
    printf("\n--- FULL INTEGRATION TEST ---\n");
    printf("Initialize all hardware...\n");

    servo_init();
    lcd_ensure_init();
    adc_init();
    adc_gpio_init(PIEZO_PIN);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1);

    uint8_t targets[6] = {40, 45, 50, 55, 59, 64};
    TargetStatus target_status = storage_load_targets(targets);
    bool targets_loaded = target_status == TARGETS_OK;
    if (targets_loaded) printf("Targets loaded from SD.\n");
    else printf("SD load failed (%s); using standard tuning defaults.\n", storage_status_text(target_status));

    printf("Ready for full test. Commands:\n");
    printf("  p - Pluck and measure\n");
    printf("  t - Tighten servo\n");
    printf("  l - Loosen servo\n");
    printf("  x - Exit\n\n");

    while (true) {
        int cmd = getchar();
        if (cmd == 'x') { servo_command(STOP, 0); break; }

        if (cmd == 'p') {
            printf("Capturing pitch...\n");
            if (capture_samples()) {
                Pitch pitch = estimate_pitch(samples, SAMPLE_COUNT, SAMPLE_RATE);
                if (pitch.valid) {
                    printf("  Measured: %.2f Hz (confidence: %.3f)\n", pitch.hz, pitch.confidence);
                    float target = note_hz(targets[0]);
                    float error = cents_error(pitch.hz, target);
                    printf("  Target: %.2f Hz (%s)\n", target, targets_loaded ? "SD file" : "default tuning");
                    printf("  Error: %.1f cents ", error);
                    if (fabsf(error) <= 5) printf("[IN TUNE]\n");
                    else if (error < 0) printf("[FLAT]\n");
                    else printf("[SHARP]\n");
                } else {
                    printf("  ERROR: Invalid pitch\n");
                }
            } else {
                printf("  ERROR: ADC timeout\n");
            }
        }

        if (cmd == 't') {
            printf("Servo: TIGHTEN (300ms)...\n");
            servo_command(TIGHTEN, 300);
            servo_wait_ms(400);
            printf("  Done\n");
        }

        if (cmd == 'l') {
            printf("Servo: LOOSEN (300ms)...\n");
            servo_command(LOOSEN, 300);
            servo_wait_ms(400);
            printf("  Done\n");
        }
    }
}

void test_loop(TestMode mode) {
    switch (mode) {
        case TEST_ADC:  test_adc(); break;
        case TEST_SERVO: test_servo(); break;
        case TEST_LCD: test_lcd(); break;
        case TEST_SD: test_sd(); break;
        case TEST_FULL: test_full(); break;
        default: printf("Invalid test mode\n");
    }
}
