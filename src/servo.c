#include "servo.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/sync.h"
#include "hardware/pwm.h"

#define PWM_FREQ_HZ 50
#define SERVO_TIGHTEN_US 1300
#define SERVO_LOOSEN_US 1700
#define PWM_TICK_HZ 1000000u
#define PWM_WRAP (PWM_TICK_HZ / PWM_FREQ_HZ - 1)

static volatile ServoState servo_state = {0};
static alarm_id_t stop_alarm = 0;

// Idle output: no pulses on GPIO45, same state as after servo_init().
static void output_off(void) {
    pwm_set_chan_level(pwm_gpio_to_slice_num(SERVO_PIN), pwm_gpio_to_channel(SERVO_PIN), 0);
    servo_state.active = false;
}

// Runs from the hardware timer interrupt, so it fires even while the main
// loop is blocked in capture, pitch estimation, SD or display work.
static int64_t burst_expired(alarm_id_t id, void *user_data) {
    (void)id; (void)user_data;
    output_off();
    stop_alarm = 0;
    return 0;
}

void servo_init(void) {
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);

    pwm_config config = pwm_get_default_config();
    // One PWM tick per microsecond regardless of the system clock.
    pwm_config_set_clkdiv(&config, (float)clock_get_hz(clk_sys) / PWM_TICK_HZ);
    pwm_config_set_wrap(&config, PWM_WRAP);
    pwm_init(slice, &config, true);
    servo_state.active = false;
    output_off();
}

void servo_command(Movement movement, uint32_t burst_duration_ms) {
    uint32_t irq_state = save_and_disable_interrupts();
    if (movement == STOP || burst_duration_ms == 0) {
        if (stop_alarm) { cancel_alarm(stop_alarm); stop_alarm = 0; }
        output_off();
        restore_interrupts(irq_state);
        return;
    }
    // An active burst keeps its original deadline; repeated requests cannot extend it.
    if (servo_state.active) {
        restore_interrupts(irq_state);
        return;
    }
    uint16_t pulse_us = movement == TIGHTEN ? SERVO_TIGHTEN_US : SERVO_LOOSEN_US;
    pwm_set_chan_level(pwm_gpio_to_slice_num(SERVO_PIN), pwm_gpio_to_channel(SERVO_PIN), pulse_us);
    servo_state.active = true;
    servo_state.burst_start_ms = to_ms_since_boot(get_absolute_time());
    servo_state.burst_duration_ms = burst_duration_ms;
    alarm_id_t id = add_alarm_in_ms(burst_duration_ms, burst_expired, NULL, true);
    if (id <= 0) { output_off(); restore_interrupts(irq_state); return; }
    stop_alarm = id;
    restore_interrupts(irq_state);
}

// Backstop for the timer interrupt: also enforces the deadline when called.
void servo_update(void) {
    if (!servo_state.active) return;
    uint32_t elapsed = to_ms_since_boot(get_absolute_time()) - servo_state.burst_start_ms;
    if (elapsed >= servo_state.burst_duration_ms) servo_command(STOP, 0);
}
