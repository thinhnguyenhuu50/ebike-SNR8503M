/**
 * @file    crc16.c
 * @brief   Bitwise CRC-16/CCITT-FALSE (small, no table; frames are short).
 */
#include "crc16.h"

uint16_t crc16_ccitt_update(uint16_t crc, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;

    while (len--) {
        crc ^= (uint16_t)((uint16_t)(*p++) << 8);
        for (int i = 0; i < 8; i++) {
            if (crc & 0x8000U) {
                crc = (uint16_t)((crc << 1) ^ 0x1021U);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

uint16_t crc16_ccitt(const void *data, size_t len)
{
    return crc16_ccitt_update(0xFFFFU, data, len);
}
