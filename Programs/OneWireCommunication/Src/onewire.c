/**
 * @file onewire.c
 * @author
 * @brief
 * @version
 * @date 08.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "onewire.h"
#include "ds18b20_timings.h"
#include "errorhandler.h"
#include "onewire_gpio.h"
#include "onewire_time.h"
#include <locale.h>
#include <stdint.h>

// NOLINTBEGIN(readability-identifier-naming)

static uint8_t OW_Abort(uint8_t status) {
   OW_RETURN_IF_ERROR(OW_ReleaseBus());
   return status;
}

uint8_t OW_Init(void) {
   uint8_t status;
   status = OW_GPIO_Init();
   if (status != EOK) {
      return status;
   }

   return EOK;
}

uint8_t OW_Reset(void) {
   uint8_t status;
   uint8_t bus_level;
   GPIOMode_t mode;
   uint8_t presence_detected;

   // Check if PD0 is in Open-Drain mode
   OW_RETURN_IF_ERROR(OW_GPIO_GetMode(OW_GPIO_PIN_0, &mode));
   if (mode != OPEN_DRAIN) {
      return ERROR_INVALID_GPIO_MODE;
   }
   // Start Reset Pulse: Pull low and wait 480us
   OW_DriveLow();
   status = delay_us(OW_RESET_LOW_TIME_US);
   if (status != EOK) {
      OW_Abort(status);
   }
   // Release Bus: Pull-up pulls bus too high
   OW_RETURN_IF_ERROR(OW_ReleaseBus());
   // Wait for presence
   OW_RETURN_IF_ERROR(delay_us(OW_PRESENCE_SAMPLE_DELAY_US));

   // Read bus level
   OW_RETURN_IF_ERROR(OW_GPIO_Read(&bus_level));
   presence_detected = (bus_level == 0U);
   // Wait recovery time
   OW_RETURN_IF_ERROR(delay_us(OW_RESET_RECOVERY_TIME_US));
   // Check if bus is high
   OW_RETURN_IF_ERROR(OW_GPIO_Read(&bus_level));
   if (bus_level == 0U) {
      return ERROR_OW_NO_PRESENCE;
   }
   if (presence_detected == 0U) {
      return ERROR_OW_NO_PRESENCE;
   }
   return EOK;
}

uint8_t OW_Write0(void) {
   uint8_t status;
   // Pull bus low
   OW_DriveLow();
   // Wait 60 us
   status = delay_us(OW_WRITE_0_LOW_TIME_US);
   if (status != EOK) {
      OW_Abort(status);
   }
   // Release bus
   OW_RETURN_IF_ERROR(OW_ReleaseBus());
   // Wait 10 us
   OW_RETURN_IF_ERROR(delay_us(OW_WRITE_0_RECOVERY_TIME_US));

   return EOK;
}

uint8_t OW_Write1(void) {
   uint8_t status;
   OW_DriveLow();
   status = delay_us(OW_WRITE_1_LOW_TIME_US);
   if (status != EOK) {
      OW_Abort(status);
   }
   OW_RETURN_IF_ERROR(OW_ReleaseBus());
   OW_RETURN_IF_ERROR(delay_us(OW_WRITE_1_RECOVERY_TIME_US));

   return EOK;
}

uint8_t OW_WriteBit(uint8_t bit) {
   if ((bit != 0U) && (bit != 1U)) {
      return ERROR_INVALID_ARGUMENT;
   }
   if (bit == 0) {
      OW_RETURN_IF_ERROR(OW_Write0());
   } else {
      OW_RETURN_IF_ERROR(OW_Write1());
   }

   return EOK;
}

uint8_t OW_WriteByte(uint8_t byte) {
   uint8_t bit;
   for (uint8_t i = 0; i < BITS_IN_BYTE; ++i) {
      bit = ((byte >> i) & 1U);
      OW_RETURN_IF_ERROR(OW_WriteBit(bit));
   }

   return EOK;
}

uint8_t OW_ReadBit(uint8_t *bit) {
   uint8_t status;
   if (bit == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   OW_DriveLow();
   status = delay_us(OW_READ_BIT_LOW_TIME_US);
   if (status != EOK) {
      OW_Abort(status);
   }
   OW_RETURN_IF_ERROR(OW_ReleaseBus());
   OW_RETURN_IF_ERROR(delay_us(OW_READ_BIT_SAMPLE_DELAY_US));
   OW_RETURN_IF_ERROR(OW_GPIO_Read(bit));
   OW_RETURN_IF_ERROR(delay_us(OW_READ_BIT_RECOVERY_TIME_US));

   return EOK;
}

uint8_t OW_ReadByte(uint8_t *byte) {
   uint8_t bit;
   if (byte == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   *byte = 0;
   for (uint8_t i = 0; i < BITS_IN_BYTE; ++i) {
      OW_RETURN_IF_ERROR(OW_ReadBit(&bit));
      if (bit) {
         *byte |= (uint8_t)(1U << i);
      }
   }

   return EOK;
}

void OW_DriveLow(void) { OW_GPIO_PD0_SetLow(); }

uint8_t OW_ReleaseBus(void) {
   GPIOMode_t mode;
   if (OW_GPIO_GetMode(OW_GPIO_PIN_0, &mode) != EOK) {
      return ERROR_INVALID_GPIO_MODE;
   }
   if (mode != OPEN_DRAIN) {
      return ERROR_INVALID_GPIO_MODE;
   }
   OW_GPIO_PD0_SetHigh();

   return EOK;
}
// NOLINTEND(readability-identifier-naming)