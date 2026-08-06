cmake_minimum_required(VERSION 3.13)

# Include Pico SDK initialization
include(pico_sdk_import.cmake)

project(rps2040_elrs_joystick C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize Pico SDK
pico_sdk_init()

add_executable(rps2040_elrs_joystick
    src/main.c
    src/crsf.c
    src/usb_descriptors.c
    src/neopixel.c
)

# Generate PIO header for WS2812 Neopixel
pico_generate_pio_header(rps2040_elrs_joystick ${CMAKE_CURRENT_LIST_DIR}/src/ws2812.pio)

target_include_directories(rps2040_elrs_joystick PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Link Pico SDK libraries & TinyUSB HID Device Stack
target_link_libraries(rps2040_elrs_joystick
    pico_stdlib
    hardware_uart
    hardware_gpio
    hardware_pio
    tinyusb_device
    tinyusb_board
)

# Disable standard stdio over UART so UART0 pins remain 100% dedicated to ELRS CRSF
pico_enable_stdio_uart(rps2040_elrs_joystick 0)
pico_enable_stdio_usb(rps2040_elrs_joystick 1)

# Generate UF2, ELF, BIN, and HEX binary output files
pico_add_extra_outputs(rps2040_elrs_joystick)
