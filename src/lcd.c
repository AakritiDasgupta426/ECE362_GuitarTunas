#include "lcd.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <math.h>
#include <string.h>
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
// Original compact 3x5 uppercase font, scaled 2x for the status screen.
#define GLYPH(a,b,c,d,e) ((a)<<12 | (b)<<9 | (c)<<6 | (d)<<3 | (e))
static uint16_t glyph(char character) {
    static const char characters[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ .:-/#!";
    static const uint16_t patterns[] = {
        GLYPH(7,5,5,5,7),GLYPH(2,6,2,2,7),GLYPH(7,1,7,4,7),GLYPH(7,1,7,1,7),
        GLYPH(5,5,7,1,1),GLYPH(7,4,7,1,7),GLYPH(7,4,7,5,7),GLYPH(7,1,2,2,2),
        GLYPH(7,5,7,5,7),GLYPH(7,5,7,1,7),
        GLYPH(2,5,7,5,5),GLYPH(6,5,6,5,6),GLYPH(3,4,4,4,3),GLYPH(6,5,5,5,6),
        GLYPH(7,4,6,4,7),GLYPH(7,4,6,4,4),GLYPH(3,4,5,5,3),GLYPH(5,5,7,5,5),
        GLYPH(7,2,2,2,7),GLYPH(1,1,1,5,2),GLYPH(5,5,6,5,5),GLYPH(4,4,4,4,7),
        GLYPH(5,7,7,5,5),GLYPH(5,7,7,7,5),GLYPH(2,5,5,5,2),GLYPH(6,5,6,4,4),
        GLYPH(2,5,5,3,1),GLYPH(6,5,6,5,5),GLYPH(3,4,2,1,6),GLYPH(7,2,2,2,2),
        GLYPH(5,5,5,5,7),GLYPH(5,5,5,5,2),GLYPH(5,5,7,7,5),GLYPH(5,5,2,5,5),
        GLYPH(5,5,2,2,2),GLYPH(7,1,2,4,7),
        GLYPH(0,0,0,0,0),GLYPH(0,0,0,0,2),GLYPH(0,2,0,2,0),GLYPH(0,0,7,0,0),
        GLYPH(1,1,2,4,4),GLYPH(5,7,5,7,5),GLYPH(2,2,2,0,2)
    };
    _Static_assert(sizeof patterns / sizeof patterns[0] == sizeof characters - 1, "Font table mismatch");
    for (unsigned index = 0; index < sizeof characters - 1; ++index) {
        if (characters[index] == character) return patterns[index];
    }
    return GLYPH(7,1,2,0,2);
}
void lcd_screen(const Screen *screen) {
    static Screen previous;
    static bool initialized = false;
    for (unsigned row = 0; row < 8; ++row) {
        if (initialized && !strcmp(previous.lines[row], screen->lines[row])) continue;
        unsigned top = row < 4 ? 20 + row * 24 : 200 + (row-4) * 24;
        rectangle(0, top, 239, top + 11, 0);
        for (unsigned column = 0; column < 28 && screen->lines[row][column]; ++column) {
            uint16_t pattern = glyph(screen->lines[row][column]);
            for (unsigned vertical = 0; vertical < 5; ++vertical) {
                for (unsigned horizontal = 0; horizontal < 3; ++horizontal) {
                    if (pattern & (1u << (14 - vertical * 3 - horizontal))) {
                        unsigned left = 8 + column * 8 + horizontal * 2;
                        unsigned y = top + vertical * 2;
                        rectangle(left, y, left + 1, y + 1, 0xffff);
                    }
                }
            }
        }
    }
    previous = *screen;
    initialized = true;
}
