#include "servo.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/pwm.h"

#define PWM_FREQ_HZ 50
#define SERVO_STOP_US 1500
#define SERVO_TIGHTEN_US 1300
#define SERVO_LOOSEN_US 1700
#define PWM_WRAP (1000000 / PWM_FREQ_HZ - 1)

static ServoState servo_state = {0};

void servo_init(void) {
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);
    uint channel = pwm_gpio_to_channel(SERVO_PIN);

    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 125.0f);
    pwm_config_set_wrap(&config, PWM_WRAP);
    pwm_init(slice, &config, true);
    pwm_set_chan_level(slice, channel, 0);
}

void servo_command(Movement movement, uint32_t burst_duration_ms) {
    uint16_t pulse_us;

    switch (movement) {
        case TIGHTEN:  pulse_us = SERVO_TIGHTEN_US; break;
        case LOOSEN:   pulse_us = SERVO_LOOSEN_US; break;
        case STOP:
        default:       pulse_us = SERVO_STOP_US; break;
    }

    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);
    uint channel = pwm_gpio_to_channel(SERVO_PIN);
    uint16_t level = (pulse_us * PWM_WRAP) / 20000;
    pwm_set_chan_level(slice, channel, level);

    servo_state.active = (movement != STOP);
    servo_state.burst_start_ms = to_ms_since_boot(get_absolute_time());
    servo_state.burst_duration_ms = burst_duration_ms;
}

void servo_update(void) {
    if (!servo_state.active) return;

    uint32_t elapsed = to_ms_since_boot(get_absolute_time()) - servo_state.burst_start_ms;
    if (elapsed >= servo_state.burst_duration_ms) {
        servo_command(STOP, 0);
        servo_state.active = false;
    }
}
