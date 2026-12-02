#include "board_config.h"
#include "logic.h"
#include "lcd.h"
#include "storage.h"
#include "controls.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/pwm.h"
#include <stdio.h>
#include <math.h>
static uint16_t samples[SAMPLE_COUNT];
static bool capture(void) {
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
int main(void) {
    stdio_init_all();
    // Keep PWM disconnected: even a nominal neutral may move an uncalibrated servo.
    gpio_init(SERVO_PIN); gpio_set_dir(SERVO_PIN, GPIO_IN);
    // TODO: Add verified 50 Hz PWM burst driver, independent timeout and physical abort.
    lcd_init();
    controls_init();
    adc_init(); adc_gpio_init(PIEZO_PIN);
    if (BATTERY_CONNECTED) adc_gpio_init(BATTERY_PIN);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1);
    unsigned selected = 0;
    uint8_t targets[] = {40, 45, 50, 55, 59, 64};
    // SD I/O is synchronous and occurs only while ADC capture and motor are stopped.
    TargetStatus sd_status = storage_load_targets(targets);
    bool sd_targets = sd_status == TARGETS_OK;
    Controller controller = {0};
    unsigned frame = 0;
    bool monitoring = true;
    while (true) {
        bool dump_samples = false;
        unsigned buttons = controls_take_events();
        if (buttons & CONTROL_NEXT) selected = (selected + 1) % 6;
        if (buttons & CONTROL_START) { controller = (Controller){0}; monitoring = true; }
        // STOP takes priority over simultaneous START. It never arms a servo.
        if (buttons & CONTROL_STOP) { controller.fault = true; monitoring = false; }
        int input;
        // Bound input work so a noisy serial sender cannot starve the UI.
        for (unsigned received = 0; received < 32; ++received) {
            input = getchar_timeout_us(0);
            if (input == PICO_ERROR_TIMEOUT) break;
            input = normalize_command(input);
            if (input >= '1' && input <= '6') selected = (unsigned)('6' - input);
            if (input == '!') { controller.fault = true; monitoring = false; }
            if (input == 's') { controller = (Controller){0}; monitoring = true; }
            if (input == 'l') {
                sd_status = storage_load_targets(targets);
                if (sd_status == TARGETS_OK) sd_targets = true;
            }
            if (input == 'r') dump_samples = true;
        }
        unsigned timestamp = to_ms_since_boot(get_absolute_time());
        ++frame;
        Pitch pitch = {0};
        bool captured = SENSOR_VERIFIED && monitoring && capture();
        if (captured) pitch = estimate_pitch(samples, SAMPLE_COUNT, SAMPLE_RATE);
        float target = note_hz(targets[selected]);
        Movement movement = controller_step(&controller, pitch, target, false, controller.fault);
        (void)movement;
        // ADC is stopped before battery channel switching or display transfers.
        int battery_raw = -1;
        if (BATTERY_CONNECTED) {
            adc_select_input(BATTERY_CHANNEL); (void)adc_read();
            battery_raw = adc_read();
        }
        // TODO: Convert raw battery ADC using confirmed divider, reference and chemistry.
        const char *capture_status = !monitoring ? "stopped" : !SENSOR_VERIFIED ? "sensor_disabled" : captured ? "ok" : "timeout";
        // Tagged CSV records are split into separate files by tools/capture_logs.py.
        // Build ID comes from CI; local builders should supply their commit ID.
        printf("D,%s,%u,%u,%u,%.3f,%.3f,%.4f,%d,", TUNAS_BUILD_ID, timestamp, frame, 6-selected, target, pitch.hz, pitch.confidence, pitch.valid);
        if (pitch.valid && isfinite(cents_error(pitch.hz, target))) printf("%.3f", cents_error(pitch.hz, target));
        printf(",%d,DISABLED,%d,%s\n", battery_raw, controller.fault, capture_status);
        // Export only a fresh successful capture, never a stale or partial buffer.
        // USB transfers happen after sampling stops; they change frame cadence,
        // not the requested intra-buffer sample rate. Do not use USB arrival time
        // as an ADC sample timestamp.
        if (dump_samples && captured) {
            for (unsigned index = 0; index < SAMPLE_COUNT; ++index) {
                printf("R,%s,%u,%u,%u,%u,%u,%u,%u\n", TUNAS_BUILD_ID, timestamp, frame, 6-selected, SAMPLE_RATE, SAMPLE_COUNT, index, samples[index]);
            }
        }
        lcd_meter(pitch, target);
        Screen screen;
        ui_format(&screen, 6-selected, targets[selected], pitch, SENSOR_VERIFIED,
                  captured, !monitoring, sd_targets, storage_status_text(sd_status));
        lcd_screen(&screen);
        sleep_ms(100);
    }
}
