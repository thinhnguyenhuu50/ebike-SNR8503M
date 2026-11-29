/**
 * @file    crc16.h
 * @brief   CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection,
 *          no final XOR). Check value for "123456789" is 0x29B1.
 *          The ESP8266 firmware uses the identical algorithm.
 */
#ifndef CRC16_H
#define CRC16_H

#include <stddef.h>
#include <stdint.h>

uint16_t crc16_ccitt(const void *data, size_t len);
uint16_t crc16_ccitt_update(uint16_t crc, const void *data, size_t len);

#endif /* CRC16_H */
