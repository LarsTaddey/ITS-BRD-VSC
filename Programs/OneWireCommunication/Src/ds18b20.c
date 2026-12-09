/**
 * @file ds18b20.c
 * @author
 * @brief
 * @version
 * @date 08.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "ds18b20.h"
#include "ds18b20_timings.h"
#include "errorhandler.h"
#include "onewire.h"
#include "onewire_gpio.h"
#include "onewire_time.h"
#include <locale.h>
#include <stdint.h>

uint8_t DS18B20_Init() {
   uint8_t status;

   status = OW_Init();
   if (status != EOK) {
      return status;
   }

   return EOK;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
uint8_t DS18B20_SearchROM(SearchState_t *search) {
   uint8_t bit;
   uint8_t complement_bit;
   uint8_t direction;
   uint8_t last_zero = 0U;
   uint8_t byte_index;
   uint8_t bit_mask;

   if (search == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   // Check if all sensors were found
   if (search->last_device_flag != 0U) {
      return ERROR_OW_NO_DEVICE;
   }
   // Reset and presence
   OW_RETURN_IF_ERROR(OW_Reset());
   // Send Search ROM command
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_SEARCH_ROM));
   // Go through all 64 bits
   for (uint8_t i = 0U; i < ROM_BYTES * BITS_IN_BYTE; ++i) {
      byte_index = i / BITS_IN_BYTE;
      bit_mask = (uint8_t)(1U << (i % BITS_IN_BYTE));
      // Read bit and complement bit
      OW_RETURN_IF_ERROR(OW_ReadBit(&bit));
      OW_RETURN_IF_ERROR(OW_ReadBit(&complement_bit));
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
            direction = (search->rom[byte_index] & bit_mask) ? 1U : 0U;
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
      OW_RETURN_IF_ERROR(OW_WriteBit(direction));
      // Save current ROM bit
      if (direction == 1U) {
         search->rom[byte_index] |= bit_mask;
      } else {
         search->rom[byte_index] &= (uint8_t)~bit_mask;
      }
   }
   // Check ROM CRC (first 7 bytes, compare with byte 7)
   OW_RETURN_IF_ERROR(DS18B20_CheckCRC(search->rom, CRC_ROM_BYTES,
                                       search->rom[CRC_ROM_BYTES]));
   // Update search state for next run
   search->last_discrepancy = last_zero;
   if (last_zero == 0U) {
      search->last_device_flag = 1U;
   }

   return EOK;
}

uint8_t DS18B20_ReadROM(uint8_t rom[ROM_BYTES]) {
   if (rom == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_ROM));
   for (uint8_t i = 0; i < BITS_IN_BYTE; ++i) {
      OW_RETURN_IF_ERROR(OW_ReadByte(&rom[i]));
   }

   return EOK;
}

uint8_t DS18B20_MatchROM(const uint8_t rom[ROM_BYTES]) {
   if (rom == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_MATCH_ROM));

   for (uint8_t i = 0; i < BITS_IN_BYTE; ++i) {
      OW_RETURN_IF_ERROR(OW_WriteByte(rom[i]));
   }

   return EOK;
}

uint8_t DS18B20_SkipROM(void) {
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_SKIP_ROM));
   return EOK;
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
uint8_t DS18B20_ConvertT(void) {
   uint8_t power_mode;
   uint8_t conversion_done = 0;
   // Read power mode
   OW_RETURN_IF_ERROR(DS18B20_ReadPowerSupply(&power_mode));

   // Start new transaction
   OW_RETURN_IF_ERROR(OW_Reset());
   OW_RETURN_IF_ERROR(DS18B20_SkipROM());
   // Start conversion
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_CONVERT_T));
   // Check if power mode is parasite or external
   if (power_mode == 0) {
      // Prevent possible pull to low
      OW_GPIO_PD0_SetHigh();
      OW_RETURN_IF_ERROR(OW_GPIO_PD0_SetMode(PUSH_PULL));
      OW_RETURN_IF_ERROR(delay_us(CONVERSION_12Bit_MAX_TIME_US));

      OW_RETURN_IF_ERROR(OW_GPIO_PD0_SetMode(OPEN_DRAIN));
   } else {
      // External power supply
      do {
         OW_RETURN_IF_ERROR(OW_ReadBit(&conversion_done));
      } while (conversion_done == 0);
   }

   return EOK;
}

uint8_t DS18B20_ReadScratchpad(DS18B20_t *sensor) {
   if (sensor == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }

   sensor->valid = 0;
   sensor->crc_ok = 0;

   OW_RETURN_IF_ERROR(OW_Reset());
   OW_RETURN_IF_ERROR(DS18B20_MatchROM(sensor->rom));
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_SCRATCHPAD));

   for (uint8_t i = 0; i < SCRATCHPAD_BYTES; ++i) {
      OW_RETURN_IF_ERROR(OW_ReadByte(&sensor->scratchpad[i]));
   }
   OW_RETURN_IF_ERROR(
       DS18B20_CheckCRC(sensor->scratchpad, CRC_SCRATCHPAD_BYTES,
                        sensor->scratchpad[CRC_SCRATCHPAD_BYTES]));
   sensor->valid = 1;
   sensor->crc_ok = 1;

   return EOK;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
uint8_t DS18B20_CheckCRC(const uint8_t *data, uint8_t length,
                         uint8_t read_crc) {
   uint8_t crc = 0U;

   if (data == NULL || length == 0U) {
      return ERROR_INVALID_ARGUMENT;
   }
   for (uint8_t i = 0U; i < length; ++i) {
      crc ^= data[i];

      for (uint8_t bit = 0U; bit < BITS_IN_BYTE; ++bit) {
         if ((crc & 0x01U) != 0U) {
            crc = (crc >> 1U) ^ DS18B20_CRC;
         } else {
            crc >>= 1U;
         }
      }
   }
   if (crc != read_crc) {
      return ERROR_DS18B20_CRC;
   }

   return EOK;
}

uint8_t DS18B20_ReadPowerSupply(uint8_t *power_mode) {
   if (power_mode == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   // Adress all Sensors
   OW_RETURN_IF_ERROR(OW_Reset());
   OW_RETURN_IF_ERROR(DS18B20_SkipROM());
   // Read power supply mode
   OW_RETURN_IF_ERROR(OW_WriteByte(DS18B20_CMD_READ_POWER_SUPPLY));
   // Read status bis
   // 0 is parasite power and 1 is external power
   OW_RETURN_IF_ERROR(OW_ReadBit(power_mode));

   return EOK;
}
