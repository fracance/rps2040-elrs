#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../src/crsf.h"

void test_crc8(void) {
    printf("[TEST] Testing CRSF CRC8 calculation...\n");
    // Example test vector for CRSF CRC8:
    // Frame type 0x16, payload all 0x00
    uint8_t dummy_buf[23];
    dummy_buf[0] = 0x16;
    memset(&dummy_buf[1], 0x00, 22);

    uint8_t crc = crsf_crc8(dummy_buf, 23);
    printf("Calculated CRC for 0x16 + 22 zeros: 0x%02X\n", crc);
}

void test_conversions(void) {
    printf("[TEST] Testing channel value conversions...\n");

    // Min raw (174) -> ~1000us -> HID -32767
    assert(crsf_to_us(CRSF_CHANNEL_MIN) >= 980 && crsf_to_us(CRSF_CHANNEL_MIN) <= 1000);
    assert(crsf_to_hid_axis(CRSF_CHANNEL_MIN) == -32767);

    // Center raw (992) -> ~1500us -> HID 0
    assert(crsf_to_us(CRSF_CHANNEL_CENTER) == 1500);
    assert(crsf_to_hid_axis(CRSF_CHANNEL_CENTER) == 0);

    // Max raw (1810) -> ~2000us -> HID 32767
    assert(crsf_to_us(CRSF_CHANNEL_MAX) >= 2000 && crsf_to_us(CRSF_CHANNEL_MAX) <= 2020);
    assert(crsf_to_hid_axis(CRSF_CHANNEL_MAX) == 32767);

    printf("Conversions passed successfully!\n");
}

void test_frame_parsing(void) {
    printf("[TEST] Testing CRSF frame state machine parser...\n");
    crsf_init();

    // Construct a synthetic CRSF packet
    // Sync (0xC8), Length (24 = type + 22 payload + crc), Type (0x16), Payload 22 bytes
    uint8_t packet[26];
    packet[0] = CRSF_SYNC_BYTE;
    packet[1] = 24; // Len = 24
    packet[2] = CRSF_FRAMETYPE_RC_CHANNELS_PACKED;

    // Pack 16 channels all set to center 992 (0x03E0)
    // 992 = 0b00111110000
    // Fill payload with bitpattern
    uint16_t in_channels[16];
    for (int i = 0; i < 16; i++) {
        in_channels[i] = 992;
    }

    uint8_t payload[22];
    payload[0]  = (in_channels[0] & 0x07FF);
    payload[1]  = ((in_channels[0] >> 8)  | (in_channels[1] << 3)) & 0xFF;
    payload[2]  = ((in_channels[1] >> 5)  | (in_channels[2] << 6)) & 0xFF;
    payload[3]  = ((in_channels[2] >> 2)) & 0xFF;
    payload[4]  = ((in_channels[2] >> 10) | (in_channels[3] << 1)) & 0xFF;
    payload[5]  = ((in_channels[3] >> 7)  | (in_channels[4] << 4)) & 0xFF;
    payload[6]  = ((in_channels[4] >> 4)  | (in_channels[5] << 7)) & 0xFF;
    payload[7]  = ((in_channels[5] >> 1)) & 0xFF;
    payload[8]  = ((in_channels[5] >> 9)  | (in_channels[6] << 2)) & 0xFF;
    payload[9]  = ((in_channels[6] >> 6)  | (in_channels[7] << 5)) & 0xFF;
    payload[10] = ((in_channels[7] >> 3)) & 0xFF;
    payload[11] = (in_channels[8] & 0x07FF);
    payload[12] = ((in_channels[8] >> 8)  | (in_channels[9] << 3)) & 0xFF;
    payload[13] = ((in_channels[9] >> 5)  | (in_channels[10] << 6)) & 0xFF;
    payload[14] = ((in_channels[10] >> 2)) & 0xFF;
    payload[15] = ((in_channels[10] >> 10)| (in_channels[11] << 1)) & 0xFF;
    payload[16] = ((in_channels[11] >> 7) | (in_channels[12] << 4)) & 0xFF;
    payload[17] = ((in_channels[12] >> 4) | (in_channels[13] << 7)) & 0xFF;
    payload[18] = ((in_channels[13] >> 1)) & 0xFF;
    payload[19] = ((in_channels[13] >> 9) | (in_channels[14] << 2)) & 0xFF;
    payload[20] = ((in_channels[14] >> 6) | (in_channels[15] << 5)) & 0xFF;
    payload[21] = ((in_channels[15] >> 3)) & 0xFF;

    memcpy(&packet[3], payload, 22);

    // Calculate CRC over type + payload
    uint8_t crc_data[23];
    crc_data[0] = CRSF_FRAMETYPE_RC_CHANNELS_PACKED;
    memcpy(&crc_data[1], payload, 22);
    packet[25] = crsf_crc8(crc_data, 23);

    // Feed bytes into parser
    uint16_t out_channels[16];
    bool valid = false;
    for (int i = 0; i < 26; i++) {
        if (crsf_parse_byte(packet[i], out_channels)) {
            valid = true;
        }
    }

    assert(valid == true);
    for (int i = 0; i < 16; i++) {
        assert(out_channels[i] == 992);
    }

    printf("Frame parsing test passed! All 16 channels parsed correctly as 992.\n");
}

int main(void) {
    printf("=== Starting CRSF Parser Unit Tests ===\n");
    test_crc8();
    test_conversions();
    test_frame_parsing();
    printf("=== All Unit Tests PASSED! ===\n");
    return 0;
}
