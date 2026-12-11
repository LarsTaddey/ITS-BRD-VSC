/**
 * @file ds18b20.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Implementation of the DS18B20 temperature sensor driver
 *
 * Implements the communication and control functions for the DS18B20 digital
 * temperature sensor
 *
 * Handles ROM identification, sensor selection, power supply detection,
 * temperature conversion and scratchpad data processing
 *
 * Verifies received data using the Dallas/Maxim CRC-8 algorithm
 *
 * Uses the 1-Wire communication module for bus access
 */

#include "ds18b20.h"
#include "common.h"
#include "errorhandler.h"
#include "onewire.h"
#include "onewire_gpio.h"
#include "onewire_time.h"
#include <stdint.h>
#include <stdlib.h>

#define CONVERSION_12Bit_MAX_TIME_US 750000U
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
#define TEMPERATURE_RESOLUTION_FACTOR 16.0f

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
uint8_t DS18B20_SearchROM(SearchState_t *search, uint8_t rom[ROM_BYTES]) {
   uint8_t bit;
   uint8_t complement_bit;
   uint8_t direction;
   uint8_t last_zero = 0U;
   uint8_t byte_index;
   uint8_t bit_mask;

   // Check if all sensors were found
   if (search->last_device_flag != 0U) {
      return ERROR_OW_NO_DEVICE;
   }
   // Reset and presence
   RETURN_IF_ERROR(OW_Reset());
   // Send Search ROM command
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_SEARCH_ROM));
   // Go through all 64 bits
   for (uint8_t i = 0U; i < ROM_BYTES * BITS_PER_BYTE; ++i) {
      byte_index = i / BITS_PER_BYTE;
      bit_mask = (uint8_t)(1U << (i % BITS_PER_BYTE));
      // Read bit and complement bit
      RETURN_IF_ERROR(OW_ReadBit(&bit));
      RETURN_IF_ERROR(OW_ReadBit(&complement_bit));
      // No device responded
      if ((bit == 1U) && (complement_bit == 1U)) {
         return ERROR_OW_SEARCH_FAILED;
      }
      // Determine direction
      if (bit != complement_bit) {
         direction = bit;
      } else {
         // Discrepancy: both 0
         if ((i + 1U) < search->last_discrepancy) {
            direction = (rom[byte_index] & bit_mask) ? 1U : 0U;
         } else if ((i + 1U) == search->last_discrepancy) {
            direction = 1U;
         } else {
            direction = 0U;
         }

         if (direction == 0U) {
            last_zero = i + 1U;
         }
      }
      // Send direction bit
      RETURN_IF_ERROR(OW_WriteBit(direction));
      // Save current ROM bit
      if (direction == 1U) {
         rom[byte_index] |= bit_mask;
      } else {
         rom[byte_index] &= (uint8_t)~bit_mask;
      }
   }
   RETURN_IF_ERROR(DS18B20_CheckCRC8(rom, ROM_BYTES));
   // Update search state for next run
   search->last_discrepancy = last_zero;
   if (last_zero == 0U) {
      search->last_device_flag = 1U;
   }

   return EOK;
}

uint8_t DS18B20_ReadROM(uint8_t rom[ROM_BYTES]) {
   RETURN_IF_ERROR(OW_Reset());
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_ROM));
   for (uint8_t i = 0; i < BITS_PER_BYTE; ++i) {
      RETURN_IF_ERROR(OW_ReadByte(&rom[i]));
   }
   RETURN_IF_ERROR(DS18B20_CheckCRC8(rom, ROM_BYTES));

   return EOK;
}

uint8_t DS18B20_MatchROM(const uint8_t rom[ROM_BYTES]) {
   RETURN_IF_ERROR(OW_Reset());
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_MATCH_ROM));
   for (uint8_t i = 0; i < BITS_PER_BYTE; ++i) {
      RETURN_IF_ERROR(OW_WriteByte(rom[i]));
   }

   return EOK;
}

uint8_t DS18B20_SkipROM(void) {
   RETURN_IF_ERROR(OW_Reset());
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_SKIP_ROM));
   return EOK;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
uint8_t DS18B20_ConverT(const uint8_t rom[ROM_BYTES]) {
   uint8_t power_mode;
   uint8_t conversion_done = 0;
   // Read power mode
   RETURN_IF_ERROR(DS18B20_ReadPowerSupply(&power_mode));

   // If no rom is given, address all sensors, otherwise the specific sensor
   if (rom == NULL) {
      RETURN_IF_ERROR(DS18B20_SkipROM());
   } else {
      RETURN_IF_ERROR(DS18B20_MatchROM(rom));
   }
   // Start conversion
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_CONVERT_T));
   // Check if power mode is parasite or external
   if (power_mode == 0) {
      // Prevent possible pull to low
      OW_GPIO_PD0_SetHigh();
      RETURN_IF_ERROR(OW_GPIO_PD0_SetMode(PUSH_PULL));
      delay_us(CONVERSION_12Bit_MAX_TIME_US);

      RETURN_IF_ERROR(OW_GPIO_PD0_SetMode(OPEN_DRAIN));
   } else {
      // External power supply
      do {
         RETURN_IF_ERROR(OW_ReadBit(&conversion_done));
      } while (conversion_done == 0);
   }

   return EOK;
}

uint8_t DS18B20_ReadScratchpad(DS18B20_t *sensor) {
   RETURN_IF_ERROR(OW_Reset());
   RETURN_IF_ERROR(DS18B20_MatchROM(sensor->rom));
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_SCRATCHPAD));
   for (uint8_t i = 0; i < SCRATCHPAD_BYTES; ++i) {
      RETURN_IF_ERROR(OW_ReadByte(&sensor->scratchpad[i]));
   }
   RETURN_IF_ERROR(DS18B20_CheckCRC8(sensor->scratchpad, SCRATCHPAD_BYTES));

   return EOK;
}

uint8_t DS18B20_CheckCRC8(const uint8_t *data, uint8_t length) {
   uint8_t crc = 0x00U;
   for (uint8_t i = 0U; i < length - 1U; i++) {
      uint8_t byte = data[i];
      for (uint8_t j = 0; j < BITS_PER_BYTE; j++) {
         uint8_t feedback = ((uint32_t)crc ^ (uint32_t)byte) & 0x01U;
         crc >>= 1U;
         byte >>= 1U;
         if (feedback != 0U) {
            crc ^= DS18B20_CRC;
         }
      }
   }

   return (crc != data[length - 1U]) ? ERROR_DS18B20_CRC_INVALID : EOK;
}

uint8_t DS18B20_ReadPowerSupply(uint8_t *power_mode) {
   // Adress all Sensors
   RETURN_IF_ERROR(OW_Reset());
   RETURN_IF_ERROR(DS18B20_SkipROM());
   // Read power supply mode
   RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_POWER_SUPPLY));
   // Read status bis
   // 0 is parasite power and 1 is external power
   RETURN_IF_ERROR(OW_ReadBit(power_mode));

   return EOK;
}

uint8_t DS18B20_ConvertTemperature(DS18B20_t *sensor) {
   int16_t temperature_signed;
   uint16_t raw_temperature =
       ((uint32_t)sensor->scratchpad[1] << BITS_PER_BYTE) |
       (uint32_t)sensor->scratchpad[0];
   temperature_signed = (int16_t)raw_temperature;
   sensor->temperature =
       (float)temperature_signed / TEMPERATURE_RESOLUTION_FACTOR;

   return EOK;
}
