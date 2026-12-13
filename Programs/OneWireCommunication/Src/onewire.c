/**
 * @file onewire.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Implementation of the 1-Wire communication protocol
 *
 * Implements the low-level 1-Wire communication protocol
 *
 * Handles reset and presence detection, read and write time slots, byte
 * transmissions and CRC-8 verification
 *
 * Uses the GPIO and timing modules to control the 1-Wire bus
 */

#include "onewire.h"
#include "errorhandler.h"
#include "onewire_gpio.h"
#include "onewire_time.h"
#include <stdint.h>

#define OW_RESET_LOW_TIME_US 480U
#define OW_RESET_HIGH_TIME_US 480U

#define OW_PRESENCE_SAMPLE_DELAY_US 70U
#define OW_RESET_RECOVERY_TIME_US 410U

#define OW_WRITE_0_LOW_TIME_US 60U
#define OW_WRITE_0_RECOVERY_TIME_US 10U
#define OW_WRITE_1_LOW_TIME_US 6U
#define OW_WRITE_1_RECOVERY_TIME_US 64U

#define OW_READ_BIT_LOW_TIME_US 6U
#define OW_READ_BIT_SAMPLE_DELAY_US 9U
#define OW_READ_BIT_RECOVERY_TIME_US 55U

// NOLINTBEGIN(readability-identifier-naming)

uint8_t OW_Init(void) { return OW_GPIOD_Init(); }

uint8_t OW_Reset(void) {
   uint8_t bus_level;
   GPIOMode_t mode;
   uint8_t presence_detected;

   // Check if PD0 is in Open-Drain mode
   RETURN_IF_ERROR(OW_GPIOD_GetMode(OW_DQ_PIN, &mode));
   if (mode != OPEN_DRAIN) {
      return ERROR_INVALID_GPIO_MODE;
   }
   // Start Reset Pulse: Pull low and wait 480us
   OW_DriveLow();
   delay_us(OW_RESET_LOW_TIME_US);
   // Release Bus: Pull-up pulls bus too high
   RETURN_IF_ERROR(OW_ReleaseBus());
   // Wait for presence
   delay_us(OW_PRESENCE_SAMPLE_DELAY_US);
   // Read bus level
   OW_GPIOD_ReadPin(OW_DQ_PIN, &bus_level);
   // When bus_level == 0, then presence detected
   presence_detected = (bus_level == 0U);
   // Wait recovery time
   delay_us(OW_RESET_RECOVERY_TIME_US);
   // Check if bus is high
   OW_GPIOD_ReadPin(OW_DQ_PIN, &bus_level);
   if (bus_level == 0U || presence_detected == 0U) {
      return ERROR_OW_NO_PRESENCE;
   }

   return EOK;
}

static uint8_t OW_Write0(void) {
   // Pull bus low
   OW_DriveLow();
   // Wait 60 us
   delay_us(OW_WRITE_0_LOW_TIME_US);
   // Release bus
   RETURN_IF_ERROR(OW_ReleaseBus());
   // Wait 10 us
   delay_us(OW_WRITE_0_RECOVERY_TIME_US);

   return EOK;
}

static uint8_t OW_Write1(void) {
   OW_DriveLow();
   delay_us(OW_WRITE_1_LOW_TIME_US);
   RETURN_IF_ERROR(OW_ReleaseBus());
   delay_us(OW_WRITE_1_RECOVERY_TIME_US);

   return EOK;
}

uint8_t OW_WriteBit(uint8_t bit) {
   if ((bit != 0U) && (bit != 1U)) {
      return ERROR_INVALID_ARGUMENT;
   }
   if (bit == 0) {
      RETURN_IF_ERROR(OW_Write0());
   } else {
      RETURN_IF_ERROR(OW_Write1());
   }

   return EOK;
}

uint8_t OW_WriteByte(uint8_t byte) {
   uint8_t bit;
   for (uint8_t i = 0; i < BITS_PER_BYTE; ++i) {
      bit = ((uint8_t)(byte >> i) & 0x01U);
      RETURN_IF_ERROR(OW_WriteBit(bit));
   }

   return EOK;
}

uint8_t OW_ReadBit(uint8_t *bit) {
   OW_DriveLow();
   delay_us(OW_READ_BIT_LOW_TIME_US);
   RETURN_IF_ERROR(OW_ReleaseBus());
   delay_us(OW_READ_BIT_SAMPLE_DELAY_US);
   OW_GPIOD_ReadPin(OW_DQ_PIN, bit);
   delay_us(OW_READ_BIT_RECOVERY_TIME_US);

   return EOK;
}

uint8_t OW_ReadByte(uint8_t *byte) {
   uint8_t bit;
   *byte = 0;
   for (uint8_t i = 0; i < BITS_PER_BYTE; ++i) {
      RETURN_IF_ERROR(OW_ReadBit(&bit));
      if (bit) {
         *byte |= (uint8_t)(1U << i);
      }
   }

   return EOK;
}

void OW_DriveLow(void) { OW_GPIOD_WritePin(OW_DQ_PIN, PIN_STATE_LOW); }

uint8_t OW_ReleaseBus(void) {
   GPIOMode_t mode;
   if (OW_GPIOD_GetMode(OW_DQ_PIN, &mode) != EOK) {
      return ERROR_INVALID_GPIO_MODE;
   }
   if (mode != OPEN_DRAIN) {
      return ERROR_INVALID_GPIO_MODE;
   }
   OW_GPIOD_WritePin(OW_DQ_PIN, PIN_STATE_HIGH);

   return EOK;
}

void OW_ReadBus(uint8_t *bus_level) { OW_GPIOD_ReadPin(OW_DQ_PIN, bus_level); }

uint8_t OW_Set_Bus_OpenDrain(void) {
   RETURN_IF_ERROR(OW_GPIOD_SetMode(OW_DQ_PIN, OPEN_DRAIN));

   return EOK;
}
uint8_t OW_Set_Bus_PushPull(void) {
   RETURN_IF_ERROR(OW_GPIOD_SetMode(OW_DQ_PIN, PUSH_PULL));

   return EOK;
}

// NOLINTEND(readability-identifier-naming)