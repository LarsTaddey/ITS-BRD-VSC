/**
 * @file onewire_gpio.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief GPIO implementation for the 1-Wire communication bus.
 * Implements the low-level GPIO operations requireds by the 1-Wire
 * communication protocol
 *
 * Handles GPIO initialization, output mode configuration and bus level control
 */

#include "onewire_gpio.h"
#include "errorhandler.h"
#include "stm32f429xx.h"
#include <stdbool.h>
#include <stdint.h>

#define GPIO_CLR_MSK 16U

uint8_t OW_GPIOD_Init(void) {
   static bool initialized = false;
   // Prevent multiple initialization
   if (initialized) {
      return ERROR_INIT;
   }
   // Set PD1 to Push-Pull
   OW_GPIOD_SetMode(OW_PU_PIN, PUSH_PULL);
   // Set PD1 to HIGH
   OW_GPIOD_WritePin(OW_PU_PIN, PIN_STATE_HIGH);

   // Set PD0 (DQ) to open-drain
   OW_GPIOD_SetMode(OW_DQ_PIN, OPEN_DRAIN);
   OW_GPIOD_WritePin(OW_DQ_PIN, PIN_STATE_HIGH);
   initialized = true;

   return EOK;
}

void OW_GPIOD_WritePin(GPIOPin_t pin, GPIOState_t state) {
   GPIOD->BSRR = (state == PIN_STATE_LOW) ? ((uint32_t)pin << GPIO_CLR_MSK)
                                          : (uint32_t)pin;
}
void OW_GPIOD_ReadPin(GPIOPin_t pin, GPIOState_t *state) {
   *state = (GPIOD->IDR) & pin;
}

uint8_t OW_GPIOD_SetMode(GPIOPin_t pin, GPIOMode_t mode) {
   switch (mode) {
   case OPEN_DRAIN:
      GPIOD->OTYPER |= pin;
      break;

   case PUSH_PULL:
      GPIOD->OTYPER &= ~(uint32_t)pin;
      break;

   default:
      return ERROR_INVALID_GPIO_MODE;
   }
   return EOK;
}

uint8_t OW_GPIOD_GetMode(GPIOPin_t pin, GPIOMode_t *mode) {
   // OTYPER = 1: open-drain; OTYPER = 0: push-pull
   if ((GPIOD->OTYPER & pin) != 0U) {
      *mode = OPEN_DRAIN;
   } else {
      *mode = PUSH_PULL;
   }
   return EOK;
}
