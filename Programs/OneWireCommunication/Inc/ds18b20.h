/**
 * @file ds18b20.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef DS18B20_H
#define DS18B20_H

// NOLINTBEGIN(readability-identifier-naming)

#include "onewire_gpio.h"
#include <stdint.h>

#define ROM_BYTES 8U
#define SCRATCHPAD_BYTES 9U
#define SENSOR_COUNT_MAX 4U
#define CRC_ROM_BYTES 7U
#define CRC_SCRATCHPAD_BYTES 8U

#define DS18B20_CMD_SEARCH_ROM 0xF0U
#define DS18B20_CMD_READ_ROM 0x33U
#define DS18B20_CMD_MATCH_ROM 0x55U
#define DS18B20_CMD_SKIP_ROM 0xCCU
#define DS18B20_CMD_ALARM_SEARCH 0xECU
#define DS18B20_CMD_CONVERT_T 0x44U
#define DS18B20_CMD_WRITE_SCRATCHPAD 0x4EU
#define DS18B20_CMD_READ_SCRATCHPAD 0xBEU
#define DS18B20_CMD_COPY_SCRATCHPAD 0x48U
#define DS18B20_CMD_RECALL 0xB8U
#define DS18B20_CMD_READ_POWER_SUPPLY 0xB4U
#define DS18B20_CRC 0x8CU

typedef struct {
   uint8_t rom[ROM_BYTES];               // 64-Bit-ROM
   float temperature;                    // Last measure Temperature in celsius
   uint8_t scratchpad[SCRATCHPAD_BYTES]; // 9 Byte Measurements
   uint8_t resolution;                   // Resolution: 9, 10, 11 or 12 bits
   uint8_t crc_ok;                       // Status der CRD-Orüfung
   uint8_t valid; // Indicates whether a valid measurement value is present
} DS18B20_t;

typedef struct {
   uint8_t rom[ROM_BYTES];
   uint8_t last_discrepancy;
   uint8_t last_device_flag;
} SearchState_t;

/**
 * @brief
 *
 * @return uint8_t
 */
uint8_t DS18B20_Init();

uint8_t DS18B20_SearchROM(SearchState_t *search);

uint8_t DS18B20_ReadROM(uint8_t rom[BITS_IN_BYTE]);

/**
 * @brief Select a specific sensor
 * Send match ROM, write 8 bytes of ROM-Adress
 *
 * @param sensor
 * @return uint8_t
 */
uint8_t DS18B20_MatchROM(const uint8_t rom[ROM_BYTES]);

uint8_t DS18B20_SkipROM(void);

/**
 * @brief Start temperature measurement of a specific single sensor.
 *
 * @param sensor
 * @return uint8_t
 */
uint8_t DS18B20_ConvertT(void);

/**
 * @brief Read 9 bytes of scratchpad from a specific single sensor.
 * Reset 1-Wire, check Presence, send Match ROM, send Read Scratchpad, read 9
 * bytes, check CRC
 *
 * @param sensor
 * @return uint8_t
 */
uint8_t DS18B20_ReadScratchpad(DS18B20_t *sensor);

uint8_t DS18B20_WriteScratchpad(uint16_t scratchpad);

uint8_t DS18B20_CheckCRC(const uint8_t *data, uint8_t length, uint8_t read_crc);

uint8_t DS18B20_ReadPowerSupply(uint8_t *power_mode);

/**
 * @brief Converts the measured temperature from bytes to decimal
 * Read first two bytes of scratchpad, shift bytes to signed 16 bit value,
 * convert hex to decimal in celsius, save result in temperature pointer
 *
 * @param temperature
 * @return uint8_t
 */
uint8_t DS18B20_ConvertTemperature(DS18B20_t *sensor);

// NOLINTEND(readability-identifier-naming)
#endif
