/**
 * @file ds18b20.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Interface for the DS18B20 digital temperature sensor
 *
 * Provides driver functions for detecting, addressing and communicating with
 * DS18B20 temperature sensors connected to a 1-Wire bus
 *
 * Includes ROM search, sensor addressing, temperature conversion, sratchpad
 * reading and temperature calculation
 */

#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>

// NOLINTBEGIN(readability-identifier-naming)

#define ROM_BYTES 8U
#define SCRATCHPAD_BYTES 9U

typedef struct {
   uint8_t rom[ROM_BYTES];               // 64-Bit-ROM
   uint8_t scratchpad[SCRATCHPAD_BYTES]; // 9 Byte Measurements
   float temperature;                    // Last measure Temperature in celsius
} DS18B20_t;

typedef struct {
   uint8_t last_discrepancy;
   uint8_t last_device_flag;
} SearchState_t;

/**
 * @brief Searches for DS18B20-Sensors on the 1-Wire-Bus
 * Performs a full Search ROM iteration an determines the ROM-Address of a
 * sensor
 *
 * The search state is managed by SearchState_t and must be preserved across
 multiple search runs
 *
 * @param search Pointer to the search structure
 * @param rom Pointer to the output buffer where a found 8 Byte ROM-Address is
 stored

 * @return uint8_t EOK on successfully found ROM-Adress, otherwise an error code
 */
uint8_t DS18B20_SearchROM(SearchState_t *search, uint8_t rom[ROM_BYTES]);

uint8_t DS18B20_ReadROM(uint8_t rom[ROM_BYTES]);

/**
 * @brief Sends the Match ROM command and the ROM-Adress
 * Addresses only one specific sensor, which is identified by its ROM-Address

 * @param rom Pointer to the 8 byte ROM-Address

 * @return uint8_t EOK on successful transmission, otherwise an error code
 */
uint8_t DS18B20_MatchROM(const uint8_t rom[ROM_BYTES]);

/**
 * @brief Sends the Skip ROM command.
 * Addresses all sensors connected to the 1-Wire-Bus at once
 *
 * @return uint8_t EOK on successful transmission, otherwise an error code
 */
uint8_t DS18B20_SkipROM(void);

/**
 * @brief Starts the temperature conversion of all sensors
 * Depending on the rom parameter either Skip ROM or Match ROM command is used.
 * If Skip ROM is used then all sensors will start measuring the temperature,
 * else only a specific sensor will start temperature measurement
 *
 * If parasite power is used a stron pull-up needs to be activated and held
 * during measurement
 *
 * @param rom Can be either NULL to start measurement for all sensors or a
 * specific ROM-Address to start measurement on one specific sensor

 * @return uint8_t EOK on successful start and measurement, otherwise an error
 code
 */
uint8_t DS18B20_ConverT(const uint8_t rom[ROM_BYTES]);

/**
 * @brief Reads the Scratchpad of the specific DS18B20 sensor
 *
 * Addresses a specific sensor through its ROM-Address und reads the full 9
 * Bytes of the Scratchpad
 *
 * After reading the first 8 Bytes of the Scratchpad will be checked for correct
 * values through CRC-Generation

 * @param sensor Pointer to the sensor structure in which the scratchpad is
 stored

 * @return uint8_t EOK on successful read and valid CRC, otherwise an error code
 */
uint8_t DS18B20_ReadScratchpad(DS18B20_t *sensor);

/**
 * @brief Checks the received data of the ROM-Address or Scratchpad by using
 CRC-Generation to calculate the CRC from read data an compare it to the
 received CRC from the sensor.
 *
 * @param data Pointer an array which either contains the ROM-Address or
 * Scratchpad
 * @param length

 * @return uint8_t EOK on valid CRC, otherwise an error code
 */
uint8_t DS18B20_CheckCRC8(const uint8_t *data, uint8_t length);

/**
 * @brief Determines the type of power supply to the sensors
 *
 * Sends the ReadPowerSupply command and reads the answer of the connected
 * sensors
 * When using Skip ROM
 * 0 = at least one sensor uses parasite power
 * 1 = every sensor uses external power supply
 *
 * @param power_mode Pointer to the variable where the received answer bit is
 stored

 * @return uint8_t EOK on successful read, otherwise an error code
 */
uint8_t DS18B20_ReadPowerSupply(uint8_t *power_mode);

/**
 * @brief Converts the measured temperature from bytes to decimal
 * Read first two bytes of scratchpad, shift bytes to signed 16 bit value,
 * convert hex to decimal in celsius, save result in temperature pointer
 *
 * @param sensor Pointer to the sensor structure where the received Scratchpad
 data is stored

 * @return uint8_t EOK on successful calculation, otherwise an error code
 */
uint8_t DS18B20_ConvertTemperature(DS18B20_t *sensor);

// NOLINTEND(readability-identifier-naming)
#endif
