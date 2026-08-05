#ifndef USB_DESCRIPTORS_H
#define USB_DESCRIPTORS_H

#include <stdint.h>
#include "tusb.h"

// USB HID Gamepad / Joystick Report Structure
typedef struct __attribute__((packed)) {
    int16_t  x;       // Roll / Aileron (-32767 .. 32767)
    int16_t  y;       // Pitch / Elevator (-32767 .. 32767)
    int16_t  z;       // Throttle (-32767 .. 32767)
    int16_t  rz;      // Yaw / Rudder (-32767 .. 32767)
    int16_t  rx;      // Aux 1 / Dial 1 (-32767 .. 32767)
    int16_t  ry;      // Aux 2 / Dial 2 (-32767 .. 32767)
    uint16_t buttons; // 16 Digital buttons (Aux 3 .. Aux 16)
} elrs_joystick_report_t;

enum {
    REPORT_ID_GAMEPAD = 1,
    REPORT_ID_COUNT
};

#endif // USB_DESCRIPTORS_H
