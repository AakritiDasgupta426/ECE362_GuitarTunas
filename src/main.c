#include "board_config.h"
#include "logic.h"
#include "lcd.h"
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
    adc_init(); adc_gpio_init(PIEZO_PIN);
    if (BATTERY_CONNECTED) adc_gpio_init(BATTERY_PIN);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1);
    unsigned selected = 0;
    const uint8_t standard[] = {40, 45, 50, 55, 59, 64};
    Controller controller = {0};
    unsigned frame = 0;
    while (true) {
        bool dump_samples = false;
        int input;
        while ((input = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
            if (input >= '1' && input <= '6') selected = (unsigned)('6' - input);
            if (input == '!') controller.fault = true;
            if (input == 'r') dump_samples = true;
        }
        unsigned timestamp = to_ms_since_boot(get_absolute_time());
        ++frame;
        Pitch pitch = {0};
        bool captured = SENSOR_VERIFIED && capture();
        if (captured) pitch = estimate_pitch(samples, SAMPLE_COUNT, SAMPLE_RATE);
        float target = note_hz(standard[selected]);
        Movement movement = controller_step(&controller, pitch, target, false, controller.fault);
        (void)movement;
        // ADC is stopped before battery channel switching or display transfers.
        int battery_raw = -1;
        if (BATTERY_CONNECTED) {
            adc_select_input(BATTERY_CHANNEL); (void)adc_read();
            battery_raw = adc_read();
        }
        // TODO: Convert raw battery ADC using confirmed divider, reference and chemistry.
        const char *capture_status = !SENSOR_VERIFIED ? "sensor_disabled" : captured ? "ok" : "timeout";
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
        // TODO: Replace fallback targets with SD/FAT file loading on SPI0.
        sleep_ms(100);
    }
}
