# RP2040 ExpressLRS (CRSF) to USB HID Joystick Firmware

This firmware converts a **Raspberry Pi Pico / RP2040** microcontroller into an ultra-low latency **USB HID Joystick / Gamepad** using RC channel data received from an **ExpressLRS (ELRS)** or CRSF-compatible receiver over UART.

Plug your Pico into your PC and use your RC transmitter (RadioMaster Pocket, Boxer, TX16S, Zorro, Jumper T-Pro, etc.) to control FPV drone simulators such as **Liftoff**, **VelociDrone**, **Uncrashed**, **Tryp FPV**, **DCL**, or RC airplane simulators (**RealFlight**, **MSFS**).

---

## Features

- ⚡ **Ultra-low latency**: 1000Hz (1ms) USB HID report rate.
- 📡 **CRSF Protocol**: Full 16-channel 11-bit decoding with hardware CRC8 validation.
- 🎮 **Standard USB Gamepad Class**:
  - **6 Analog Axes**: Roll (X), Pitch (Y), Throttle (Z), Yaw (Rz), Aux 1 (Rx), Aux 2 (Ry).
  - **16 Digital Buttons**: Aux 3 through Aux 16 (Arm switch, turtle mode, flight modes, etc.).
- 💡 **Status Indicator LED (Pico & Waveshare RP2040-Zero)**:
  - 🔵 **Blinking Cyan/Blue** (or Blinking GP25 LED): Searching / waiting for ELRS CRSF signal.
  - 🟢 **Solid Green** (or Solid GP25 LED): Valid CRSF signal received & active.

---

## Wiring Diagram

Connect your ExpressLRS (or CRSF) receiver to the Raspberry Pi Pico as follows:

| ELRS Receiver Pin | RP2040 / Pico Pin | Pin Function |
| :--- | :--- | :--- |
| **TX** | **GPIO 1 (Pin 2)** | UART0 RX (Serial data from receiver) |
| **RX** | **GPIO 0 (Pin 1)** | UART0 TX (Optional telemetry) |
| **VCC / 5V** | **VBUS (Pin 40)** | 5V Power from USB |
| **GND** | **GND (Pin 3 or 8)** | Ground |

> [!NOTE]
> The default baud rate is set to **420,000 baud** (the standard ExpressLRS default CRSF baud rate). Ensure your ELRS receiver baud rate is set to 420k (or adjust `BAUD_RATE` in `src/main.c`).

---

## Channel & Axis Mapping

| CRSF Channel | HID Axis / Button | Standard Function | Range |
| :--- | :--- | :--- | :--- |
| **Channel 1** | Axis **X** | Roll / Aileron | `-32767` to `32767` |
| **Channel 2** | Axis **Y** | Pitch / Elevator | `-32767` to `32767` |
| **Channel 3** | Axis **Z** | Throttle | `-32767` to `32767` |
| **Channel 4** | Axis **Rz** | Yaw / Rudder | `-32767` to `32767` |
| **Channel 5** | Axis **Rx** & Button 1 | Aux 1 (Arm Switch) | `-32767` to `32767` |
| **Channel 6** | Axis **Ry** & Button 2 | Aux 2 (Mode Switch)| `-32767` to `32767` |
| **Channel 7 - 16** | Buttons **3 - 12** | Aux 3 - Aux 12 | 0 / 1 (Off / On) |

---

## Flashing Pre-built UF2 Firmware

1. Hold down the **BOOTSEL** button on your RP2040 / Pico board while plugging in the USB cable.
2. The board will mount as a USB mass storage drive named `RPI-RP2`.
3. Drag and drop the compiled `rps2040_elrs_joystick.uf2` file into the `RPI-RP2` drive.
4. The Pico will automatically reboot and start acting as a USB Joystick.

---

## Building from Source

### Prerequisites
- `cmake` ($\ge 3.13$)
- `ninja` or `make`
- `arm-none-eabi-gcc` compiler toolchain

### Build Commands

```bash
# 1. Create build directory
mkdir build && cd build

# 2. Configure project with CMake (will auto-fetch Pico SDK if PICO_SDK_PATH is not set)
cmake .. -DPICO_BOARD=pico

# 3. Compile firmware binary
make -j$(nproc)
```

The resulting firmware files will be located in the `build/` directory:
- `rps2040_elrs_joystick.uf2` (Ready to flash via BOOTSEL)
- `rps2040_elrs_joystick.elf` (Debug executable)

---

## Verification & Testing

### Linux
Verify the recognized USB Gamepad using `jstest` or `evtest`:
```bash
jstest /dev/input/js0
```

### Windows
1. Press `Win + R`, type `joy.cpl`, and press Enter.
2. Select **ExpressLRS USB Joystick** and click **Properties** to view axis movements and button triggers in real time.