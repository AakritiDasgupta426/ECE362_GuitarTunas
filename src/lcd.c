#include "lcd.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <math.h>
#if LCD_SPI_INDEX == 1
#define LCD_SPI spi1
#elif LCD_SPI_INDEX == 0
#define LCD_SPI spi0
#else
#error "LCD_SPI_INDEX must be 0 or 1"
#endif
static void command(uint8_t value, const uint8_t *data, size_t count) {
    gpio_put(LCD_CS, 0); gpio_put(LCD_DC, 0);
    spi_write_blocking(LCD_SPI, &value, 1);
    gpio_put(LCD_DC, 1);
    if (count) spi_write_blocking(LCD_SPI, data, count);
    gpio_put(LCD_CS, 1);
}
static void rectangle(unsigned left, unsigned top, unsigned right, unsigned bottom, uint16_t color) {
    uint8_t columns[] = {left >> 8, left, right >> 8, right};
    uint8_t rows[] = {top >> 8, top, bottom >> 8, bottom};
    command(0x2a, columns, 4); command(0x2b, rows, 4);
    command(0x2c, NULL, 0);
    uint8_t pixel[] = {color >> 8, color};
    gpio_put(LCD_CS, 0);
    for (unsigned index = 0; index < (right-left+1)*(bottom-top+1); ++index) spi_write_blocking(LCD_SPI, pixel, 2);
    gpio_put(LCD_CS, 1);
}
void lcd_init(void) {
    spi_init(LCD_SPI, 1000000);
    gpio_set_function(LCD_SCK, GPIO_FUNC_SPI);
    gpio_set_function(LCD_MOSI, GPIO_FUNC_SPI);
    const unsigned outputs[] = {LCD_CS, LCD_DC, LCD_RESET};
    for (unsigned index = 0; index < 3; ++index) { gpio_init(outputs[index]); gpio_set_dir(outputs[index], GPIO_OUT); gpio_put(outputs[index], 1); }
    gpio_put(LCD_RESET, 0); sleep_ms(20); gpio_put(LCD_RESET, 1); sleep_ms(150);
    command(0x01, NULL, 0); sleep_ms(150);
    command(0x11, NULL, 0); sleep_ms(120);
    uint8_t format = 0x55, rotation = 0x48;
    command(0x3a, &format, 1); command(0x36, &rotation, 1);
    command(0x29, NULL, 0);
    // TODO: Confirm module power/gamma initialization, orientation and backlight wiring.
    rectangle(0, 0, 239, 319, 0);
}
void lcd_meter(Pitch pitch, float target) {
    float error = cents_error(pitch.hz, target);
    rectangle(0, 140, 239, 179, 0);
    rectangle(119, 140, 120, 179, 0xffff);
    if (!pitch.valid || !isfinite(error)) return;
    int position = 120 + (int)fmaxf(-110, fminf(110, error));
    rectangle(position-3, 150, position+3, 169, fabsf(error) <= 5 ? 0x07e0 : 0xf800);
}
