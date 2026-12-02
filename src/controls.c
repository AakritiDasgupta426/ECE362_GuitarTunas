#include "controls.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/sync.h"
static const int pins[] = {SELECT_BUTTON_PIN, START_BUTTON_PIN, STOP_BUTTON_PIN};
static volatile unsigned pending;
static uint32_t last_press[3];
static void button_irq(unsigned gpio, uint32_t events) {
    if (!(events & GPIO_IRQ_EDGE_FALL)) return;
    uint32_t now = to_ms_since_boot(get_absolute_time());
    for (unsigned index = 0; index < 3; ++index) {
        if (pins[index] >= 0 && gpio == (unsigned)pins[index] && now - last_press[index] >= 50) {
            last_press[index] = now;
            pending |= 1u << index;
        }
    }
}
void controls_init(void) {
    for (unsigned index = 0; index < 3; ++index) {
        if (pins[index] < 0) continue;
        gpio_init(pins[index]);
        gpio_set_dir(pins[index], GPIO_IN);
        gpio_pull_up(pins[index]);
        gpio_set_irq_enabled_with_callback(pins[index], GPIO_IRQ_EDGE_FALL, true, button_irq);
    }
}
unsigned controls_take_events(void) {
    uint32_t interrupts = save_and_disable_interrupts();
    unsigned events = pending;
    pending = 0;
    restore_interrupts(interrupts);
    return events;
}
