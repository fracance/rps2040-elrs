#ifndef CRSF_H
#define CRSF_H

#include <stdint.h>
#include <stdbool.h>

// CRSF Protocol Definitions
#define CRSF_SYNC_BYTE                       0xC8
#define CRSF_ADDRESS_FLIGHT_CONTROLLER       0xC8
#define CRSF_ADDRESS_RADIO_TRANSMITTER       0xEA
#define CRSF_ADDRESS_RECEIVER                0xEC
#define CRSF_ADDRESS_TRANSMITTER             0xEE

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
    uint8_t crc_calc;
    uint8_t payload_buf[CRSF_MAX_PAYLOAD_SIZE];
    uint32_t last_valid_frame_ms;
} crsf_parser_t;

typedef struct {
    uint32_t total_bytes;
    uint32_t valid_frames;
    uint32_t crc_errors;
    uint8_t last_frame_type;
    uint8_t last_calc_crc;
    uint8_t last_recv_crc;
} crsf_stats_t;

void crsf_init(void);
uint8_t crsf_crc8(const uint8_t *ptr, uint8_t len);
bool crsf_parse_byte_ts(uint8_t b, uint16_t channels[16], uint32_t current_ms);
bool crsf_parse_byte(uint8_t b, uint16_t channels[16]);
uint32_t crsf_get_last_valid_frame_ms(void);
void crsf_get_stats(crsf_stats_t *stats);

uint16_t crsf_to_us(uint16_t raw_val);
int16_t crsf_to_hid_axis(uint16_t raw_val);
bool crsf_is_timed_out(uint32_t timeout_ms, uint32_t current_ms);

#endif // CRSF_H
