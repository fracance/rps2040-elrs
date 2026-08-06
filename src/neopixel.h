#ifndef _NEOPIXEL_H_
#define _NEOPIXEL_H_

#include <stdint.h>
#include <stdbool.h>
#include "pico/types.h"

#define NEOPIXEL_PIN 16 // Default GPIO pin for Neopixel on Waveshare RP2040-Zero

// Predefined status colors (R, G, B)
#define COLOR_OFF          0x00, 0x00, 0x00
#define COLOR_SEARCHING    0x00, 0x40, 0x80 // Amber/Blue searching blink (R:0, G:64, B:128)
#define COLOR_ACTIVE       0x00, 0x80, 0x00 // Solid Green (Active CRSF signal)
#define COLOR_DISCONNECTED 0x80, 0x00, 0x00 // Red (Error/Disconnected)

void neopixel_init(uint pin);
void neopixel_set_rgb(uint8_t red, uint8_t green, uint8_t blue);

#endif // _NEOPIXEL_H_
