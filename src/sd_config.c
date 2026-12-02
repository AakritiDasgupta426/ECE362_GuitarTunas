#include "board_config.h"
#include "hw_config.h"
#if SD_SPI_INDEX != 0
#error "This SD configuration currently supports SPI0 only"
#endif
static spi_t sd_spi = {
    .hw_inst = spi0,
    .sck_gpio = SD_SCK,
    .mosi_gpio = SD_MOSI,
    .miso_gpio = SD_MISO,
    // Conservative transfer speed for breadboard wires; initialization is slower.
    .baud_rate = 1000000
};
static sd_spi_if_t interface = {.spi = &sd_spi, .ss_gpio = SD_CS};
static sd_card_t card = {.type = SD_IF_SPI, .spi_if_p = &interface};
size_t sd_get_num(void) { return 1; }
sd_card_t *sd_get_by_num(size_t number) { return number == 0 ? &card : NULL; }
