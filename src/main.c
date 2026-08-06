#include <stdio.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"
#include "tusb.h"

#include "crsf.h"
#include "usb_descriptors.h"
#include "neopixel.h"

// Configuration Defines
#define UART_ID          uart0
#define BAUD_RATE        420000
#define UART_TX_PIN      0
#define UART_RX_PIN      1
#define LED_PIN          25

// Global channel storage and status state
static uint16_t crsf_channels[CRSF_NUM_CHANNELS];
static elrs_joystick_report_t joystick_report;
static uint32_t last_led_toggle_ms = 0;
static bool led_state = false;
static enum { LED_MODE_OFF, LED_MODE_SEARCHING, LED_MODE_ACTIVE } last_led_mode = LED_MODE_OFF;

void init_hardware(void) {
    // Initialize standard I/O
    stdio_init_all();

    // Initialize Standard Onboard GPIO LED (GP25 for Pico)
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, false);

    // Initialize Waveshare RP2040-Zero Neopixel (GPIO 16)
    neopixel_init(NEOPIXEL_PIN);

    // Initialize UART for ExpressLRS CRSF protocol at 420,000 baud
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);

    // Disable hardware flow control, 8 data bits, 1 stop bit, no parity
    uart_set_hw_flow(UART_ID, false, false);
    uart_set_format(UART_ID, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(UART_ID, true);

    // Initialize TinyUSB stack in device mode
    tusb_init();

    // Initialize CRSF protocol parser
    crsf_init();

    // Initialize default channel values (stick centers ~1500us, throttle low ~1000us)
    for (int i = 0; i < CRSF_NUM_CHANNELS; i++) {
        crsf_channels[i] = CRSF_CHANNEL_CENTER;
    }
    crsf_channels[2] = CRSF_CHANNEL_MIN; // Throttle down by default
}

static void update_hid_report(void) {
    // Map main stick axes (Ch1-Ch4)
    joystick_report.x  = crsf_to_hid_axis(crsf_channels[0]); // Roll / Aileron
    joystick_report.y  = crsf_to_hid_axis(crsf_channels[1]); // Pitch / Elevator
    joystick_report.z  = crsf_to_hid_axis(crsf_channels[2]); // Throttle
    joystick_report.rz = crsf_to_hid_axis(crsf_channels[3]); // Yaw / Rudder

    // Map auxiliary axes (Ch5-Ch6)
    joystick_report.rx = crsf_to_hid_axis(crsf_channels[4]); // Aux 1
    joystick_report.ry = crsf_to_hid_axis(crsf_channels[5]); // Aux 2

    // Map channels 5 through 16 to digital buttons (Threshold > 1500us / 992 raw)
    uint16_t buttons_mask = 0;
    for (int b = 0; b < 12; b++) { // Ch5 to Ch16 -> Buttons 1 to 12
        if (crsf_channels[4 + b] > CRSF_CHANNEL_CENTER) {
            buttons_mask |= (1 << b);
        }
    }
    joystick_report.buttons = buttons_mask;
}

static void send_hid_report(void) {
    // Send report only if TinyUSB HID interface is ready
    if (tud_hid_ready()) {
        tud_hid_report(REPORT_ID_GAMEPAD, &joystick_report, sizeof(joystick_report));
    }
}

static void handle_led_status(uint32_t current_ms) {
    uint32_t last_valid_frame = crsf_get_last_valid_frame_ms();
    bool is_active = (last_valid_frame > 0) && (current_ms - last_valid_frame < 500);

    if (is_active) {
        // Active Link Mode: Set to Solid GREEN when entering active state
        if (last_led_mode != LED_MODE_ACTIVE) {
            last_led_mode = LED_MODE_ACTIVE;
            gpio_put(LED_PIN, true);
            neopixel_set_rgb(COLOR_ACTIVE); // Solid Green
        }
    } else {
        // Searching Mode: Blink Cyan/Blue every 250ms
        if (last_led_mode == LED_MODE_ACTIVE || (current_ms - last_led_toggle_ms >= 250)) {
            last_led_mode = LED_MODE_SEARCHING;
            last_led_toggle_ms = current_ms;
            led_state = !led_state;
            gpio_put(LED_PIN, led_state);

            if (led_state) {
                neopixel_set_rgb(COLOR_SEARCHING); // Cyan/Blue ON
            } else {
                neopixel_set_rgb(COLOR_OFF);       // OFF
            }
        }
    }
}

int main(void) {
    init_hardware();

    while (1) {
        // Run TinyUSB background task
        tud_task();

        uint32_t now = to_ms_since_boot(get_absolute_time());

        // Process incoming UART bytes from ELRS receiver at maximum hardware speed
        while (uart_is_readable(UART_ID)) {
            uint8_t b = uart_getc(UART_ID);

            if (crsf_parse_byte_ts(b, crsf_channels, now)) {
                update_hid_report();
                send_hid_report();
            }
        }

        // Update LED status indicator on state changes only
        handle_led_status(now);
    }

    return 0;
}
