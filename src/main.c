#include "board_config.h"
#include "logic.h"
#include "lcd.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/pwm.h"
#include <stdio.h>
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
    adc_init(); adc_gpio_init(PIEZO_PIN); adc_gpio_init(BATTERY_PIN);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1);
    unsigned selected = 0;
    const uint8_t standard[] = {40, 45, 50, 55, 59, 64};
    Controller controller = {0};
    while (true) {
        int input = getchar_timeout_us(0);
        if (input >= '1' && input <= '6') selected = (unsigned)('6' - input);
        if (input == '!') controller.fault = true;
        Pitch pitch = {0};
        if (SENSOR_VERIFIED && capture()) pitch = estimate_pitch(samples, SAMPLE_COUNT, SAMPLE_RATE);
        float target = note_hz(standard[selected]);
        Movement movement = controller_step(&controller, pitch, target, false, input == '!');
        (void)movement;
        // ADC is stopped before battery channel switching or display transfers.
        adc_select_input(BATTERY_CHANNEL); (void)adc_read();
        unsigned battery_raw = adc_read();
        // TODO: Convert raw battery ADC using confirmed divider, reference and chemistry.
        printf("string=%u target=%.2f measured=%.2f valid=%d battery_raw=%u motor=DISABLED\n", 6-selected, target, pitch.hz, pitch.valid, battery_raw);
        lcd_meter(pitch, target);
        // TODO: Replace fallback targets with SD/FAT file loading after SPI1 confirmation.
        sleep_ms(100);
    }
}
