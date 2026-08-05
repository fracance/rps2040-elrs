#ifndef CRSF_H
#define CRSF_H

#include <stdint.h>
#include <stdbool.h>

// CRSF Protocol Definitions
#define CRSF_SYNC_BYTE                       0xC8
#define CRSF_FRAMETYPE_LINK_STATISTICS       0x14
#define CRSF_FRAMETYPE_RC_CHANNELS_PACKED    0x16
#define CRSF_MAX_PAYLOAD_SIZE                64
#define CRSF_NUM_CHANNELS                    16

// Raw CRSF channel values (11-bit)
#define CRSF_CHANNEL_MIN                     174   // ~1000us
#define CRSF_CHANNEL_VALUE_SPAN              1636  // 1810 - 174
#define CRSF_CHANNEL_CENTER                  992   // ~1500us
#define CRSF_CHANNEL_MAX                     1810  // ~2000us

// HID Axis Output Bounds (-32767 to 32767)
#define HID_AXIS_MIN                         -32767
#define HID_AXIS_MAX                         32767

typedef enum {
    CRSF_STATE_SYNC = 0,
    CRSF_STATE_LEN,
    CRSF_STATE_TYPE,
    CRSF_STATE_PAYLOAD,
    CRSF_STATE_CRC
} crsf_state_t;

typedef struct {
    crsf_state_t state;
    uint8_t payload_len;
    uint8_t frame_type;
    uint8_t payload_idx;
    uint8_t payload_buf[CRSF_MAX_PAYLOAD_SIZE];
    uint32_t last_valid_frame_ms;
} crsf_parser_t;

/**
 * @brief Initialize the CRSF parser module.
 */
void crsf_init(void);

/**
 * @brief Calculate CRC8 DVB-S2 over given data buffer.
 * @param ptr Data pointer.
 * @param len Data length in bytes.
 * @return 8-bit CRC value.
 */
uint8_t crsf_crc8(const uint8_t *ptr, uint8_t len);

/**
 * @brief Feed a single byte into the CRSF state machine parser.
 * @param b Input byte read from UART RX.
 * @param channels Array of 16 uint16_t to store decoded channel raw values.
 * @return true if a complete, valid RC_CHANNELS_PACKED frame was parsed.
 */
bool crsf_parse_byte(uint8_t b, uint16_t channels[16]);

/**
 * @brief Convert raw 11-bit CRSF channel value (174..1810) to microseconds (1000..2000).
 */
uint16_t crsf_to_us(uint16_t raw_val);

/**
 * @brief Convert raw 11-bit CRSF channel value to 16-bit signed USB HID Axis (-32767..32767).
 */
int16_t crsf_to_hid_axis(uint16_t raw_val);

/**
 * @brief Check if CRSF signal has timed out (failsafe).
 * @param timeout_ms Timeout threshold in milliseconds.
 * @param current_ms Current system uptime in milliseconds.
 * @return true if timed out, false if active signal.
 */
bool crsf_is_timed_out(uint32_t timeout_ms, uint32_t current_ms);

#endif // CRSF_H
