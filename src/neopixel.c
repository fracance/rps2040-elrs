#include "neopixel.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

static PIO pio_inst = pio0;
static uint sm_inst = 0;
static uint pin_num = NEOPIXEL_PIN;

void neopixel_init(uint pin) {
    pin_num = pin;
    uint offset = pio_add_program(pio_inst, &ws2812_program);
    ws2812_program_init(pio_inst, sm_inst, offset, pin_num, 800000, false);
    neopixel_set_rgb(COLOR_OFF);
}

void neopixel_set_rgb(uint8_t red, uint8_t green, uint8_t blue) {
    // WS2812 expects 24-bit GRB (Green, Red, Blue) order MSB first
    uint32_t grb = ((uint32_t)green << 16) | ((uint32_t)red << 8) | (uint32_t)blue;
    pio_sm_put_blocking(pio_inst, sm_inst, grb << 8);
}
