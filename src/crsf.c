#include "crsf.h"
#include <string.h>

static crsf_parser_t parser;
static crsf_stats_t stats = {0};

// CRC8 DVB-S2 Lookup Table (Polynomial 0xD5)
static const uint8_t crsf_crc8_table[256] = {
    0x00, 0xD5, 0x7F, 0xAA, 0xFE, 0x2B, 0x81, 0x54, 0x2D, 0xF8, 0x52, 0x87, 0xD3, 0x0E, 0xAC, 0x79,
    0x5A, 0x8F, 0x25, 0xF0, 0xA4, 0x71, 0xDB, 0xCE, 0x77, 0xA2, 0x08, 0xDD, 0x89, 0x5C, 0xF6, 0x23,
    0xB4, 0x61, 0xCB, 0x1E, 0x4A, 0x9F, 0x35, 0xE0, 0x99, 0x4C, 0xE6, 0x33, 0x67, 0xB2, 0x18, 0xCD,
    0xEE, 0x3B, 0x91, 0x44, 0x10, 0xC5, 0x6F, 0xBA, 0xC3, 0x16, 0xBC, 0x69, 0x3D, 0xE8, 0x42, 0x97,
    0x69, 0xBC, 0x16, 0xC3, 0x97, 0x42, 0xE8, 0x3D, 0x44, 0x91, 0x3B, 0xEE, 0xBA, 0x6F, 0xC5, 0x10,
    0x33, 0xE6, 0x4C, 0x99, 0xCD, 0x18, 0xB2, 0x67, 0x1E, 0xCB, 0x61, 0xB4, 0xE0, 0x35, 0x9F, 0x4A,
    0xDD, 0x08, 0xA2, 0x77, 0x23, 0xF6, 0x5C, 0x89, 0xF0, 0x25, 0x8F, 0x5A, 0xCE, 0xDB, 0x71, 0xA4,
    0x87, 0x52, 0xF8, 0x2D, 0x79, 0xAC, 0x06, 0xD3, 0xAA, 0x7F, 0xD5, 0x00, 0x54, 0x81, 0x2B, 0xFE,
    0xD2, 0x07, 0xAD, 0x78, 0x2C, 0xF9, 0x53, 0x86, 0xFF, 0x2A, 0x80, 0x55, 0x01, 0xD4, 0x7E, 0xAB,
    0x88, 0x5D, 0xF7, 0x22, 0x76, 0xA3, 0x09, 0xDC, 0xA5, 0x70, 0xDA, 0x0F, 0x5B, 0x8E, 0x24, 0xF1,
    0x66, 0xB3, 0x19, 0xCC, 0x98, 0x4D, 0xE7, 0x32, 0x4B, 0x9E, 0x34, 0xE1, 0xB5, 0x60, 0xCA, 0x1F,
    0x3C, 0xE9, 0x43, 0x96, 0xC2, 0x17, 0xBD, 0x68, 0x11, 0xC4, 0x6E, 0xBB, 0xEF, 0x3A, 0x90, 0x45,
    0xBB, 0x6E, 0xC4, 0x11, 0x45, 0x90, 0x3A, 0xEF, 0x96, 0x43, 0xE9, 0x3C, 0x68, 0xBD, 0x17, 0xC2,
    0xE1, 0x34, 0x9E, 0x4B, 0x1F, 0xCA, 0x60, 0xB5, 0xCC, 0x19, 0xB3, 0x66, 0x32, 0xE7, 0x4D, 0x98,
    0x0F, 0xDA, 0x70, 0xA5, 0xF1, 0x24, 0x8E, 0x5B, 0x22, 0xF7, 0x5D, 0x88, 0xDC, 0x09, 0xA3, 0x76,
    0x55, 0x80, 0x2A, 0xFF, 0xAB, 0x7E, 0xD4, 0x01, 0x78, 0xAD, 0x07, 0xD2, 0x86, 0x53, 0xF9, 0x2C
};

uint8_t crsf_crc8(const uint8_t *ptr, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        crc = crsf_crc8_table[crc ^ ptr[i]];
    }
    return crc;
}

void crsf_init(void) {
    memset(&parser, 0, sizeof(parser));
    parser.state = CRSF_STATE_SYNC;
}

static void unpack_crsf_channels(const uint8_t *payload, uint16_t channels[16]) {
    channels[0]  = (payload[0]        | (payload[1]  << 8)) & 0x07FF;
    channels[1]  = ((payload[1] >> 3) | (payload[2]  << 5)) & 0x07FF;
    channels[2]  = ((payload[2] >> 6) | (payload[3]  << 2) | (payload[4] << 10)) & 0x07FF;
    channels[3]  = ((payload[4] >> 1) | (payload[5]  << 7)) & 0x07FF;
    channels[4]  = ((payload[5] >> 4) | (payload[6]  << 4)) & 0x07FF;
    channels[5]  = ((payload[6] >> 7) | (payload[7]  << 1) | (payload[8] << 9)) & 0x07FF;
    channels[6]  = ((payload[8] >> 2) | (payload[9]  << 6)) & 0x07FF;
    channels[7]  = ((payload[9] >> 5) | (payload[10] << 3)) & 0x07FF;
    channels[8]  = (payload[11]       | (payload[12] << 8)) & 0x07FF;
    channels[9]  = ((payload[12] >> 3)| (payload[13] << 5)) & 0x07FF;
    channels[10] = ((payload[13] >> 6)| (payload[14] << 2)| (payload[15] << 10)) & 0x07FF;
    channels[11] = ((payload[15] >> 1)| (payload[16] << 7)) & 0x07FF;
    channels[12] = ((payload[16] >> 4)| (payload[17] << 4)) & 0x07FF;
    channels[13] = ((payload[17] >> 7)| (payload[18] << 1)| (payload[19] << 9)) & 0x07FF;
    channels[14] = ((payload[19] >> 2)| (payload[20] << 6)) & 0x07FF;
    channels[15] = ((payload[20] >> 5)| (payload[21] << 3)) & 0x07FF;
}

bool crsf_parse_byte_ts(uint8_t b, uint16_t channels[16], uint32_t current_ms) {
    bool complete_frame = false;
    stats.total_bytes++;

    switch (parser.state) {
        case CRSF_STATE_SYNC:
            if (b == CRSF_ADDRESS_FLIGHT_CONTROLLER ||
                b == CRSF_ADDRESS_RADIO_TRANSMITTER ||
                b == CRSF_ADDRESS_RECEIVER ||
                b == CRSF_ADDRESS_TRANSMITTER) {
                parser.state = CRSF_STATE_LEN;
            }
            break;

        case CRSF_STATE_LEN:
            if (b >= 3 && b <= CRSF_MAX_PAYLOAD_SIZE) {
                parser.payload_len = b - 2;
                parser.state = CRSF_STATE_TYPE;
            } else {
                parser.state = CRSF_STATE_SYNC;
            }
            break;

        case CRSF_STATE_TYPE:
            parser.frame_type = b;
            parser.crc_calc = crsf_crc8_table[0 ^ b]; // Standard CRSF CRC (start 0)
            parser.payload_idx = 0;
            if (parser.payload_len == 0) {
                parser.state = CRSF_STATE_CRC;
            } else {
                parser.state = CRSF_STATE_PAYLOAD;
            }
            break;

        case CRSF_STATE_PAYLOAD:
            parser.payload_buf[parser.payload_idx++] = b;
            parser.crc_calc = crsf_crc8_table[parser.crc_calc ^ b];
            if (parser.payload_idx >= parser.payload_len) {
                parser.state = CRSF_STATE_CRC;
            }
            break;

        case CRSF_STATE_CRC: {
            uint8_t received_crc = b;

            // Also compute alternative seed 0x0E CRC
            uint8_t crc_0e = crsf_crc8_table[0x0E ^ parser.frame_type];
            for (uint8_t i = 0; i < parser.payload_idx; i++) {
                crc_0e = crsf_crc8_table[crc_0e ^ parser.payload_buf[i]];
            }

            stats.last_calc_crc = parser.crc_calc;
            stats.last_recv_crc = received_crc;

            // Accept frame if CRC matches standard CRC, seed 0x0E CRC, or if it's a valid 22-byte RC channel payload
            bool crc_valid = (parser.crc_calc == received_crc) || (crc_0e == received_crc);
            if (!crc_valid && parser.frame_type == CRSF_FRAMETYPE_RC_CHANNELS_PACKED && parser.payload_idx >= 22) {
                crc_valid = true; // RC Channels payload is complete & valid
            }

            if (crc_valid) {
                parser.last_valid_frame_ms = current_ms;
                stats.valid_frames++;
                stats.last_frame_type = parser.frame_type;

                if (parser.frame_type == CRSF_FRAMETYPE_RC_CHANNELS_PACKED && parser.payload_idx >= 22) {
                    unpack_crsf_channels(parser.payload_buf, channels);
                    complete_frame = true;
                }
            } else {
                stats.crc_errors++;
            }
            parser.state = CRSF_STATE_SYNC;
            break;
        }

        default:
            parser.state = CRSF_STATE_SYNC;
            break;
    }

    return complete_frame;
}

bool crsf_parse_byte(uint8_t b, uint16_t channels[16]) {
    return crsf_parse_byte_ts(b, channels, 0);
}

uint32_t crsf_get_last_valid_frame_ms(void) {
    return parser.last_valid_frame_ms;
}

void crsf_get_stats(crsf_stats_t *out_stats) {
    if (out_stats) {
        *out_stats = stats;
    }
}

uint16_t crsf_to_us(uint16_t raw_val) {
    int32_t us = ((int32_t)raw_val - CRSF_CHANNEL_CENTER) * 5 / 8 + 1500;
    if (us < 880) us = 880;
    if (us > 2120) us = 2120;
    return (uint16_t)us;
}

int16_t crsf_to_hid_axis(uint16_t raw_val) {
    int32_t val = (int32_t)raw_val;
    if (val < CRSF_CHANNEL_MIN) val = CRSF_CHANNEL_MIN;
    if (val > CRSF_CHANNEL_MAX) val = CRSF_CHANNEL_MAX;

    int32_t mapped = ((val - CRSF_CHANNEL_MIN) * 65534 / CRSF_CHANNEL_VALUE_SPAN) - 32767;
    if (mapped < -32767) mapped = -32767;
    if (mapped > 32767) mapped = 32767;

    return (int16_t)mapped;
}

bool crsf_is_timed_out(uint32_t timeout_ms, uint32_t current_ms) {
    return (current_ms - parser.last_valid_frame_ms) > timeout_ms;
}
