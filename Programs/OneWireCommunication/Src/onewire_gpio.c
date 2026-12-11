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
#include "common.h"
#include "errorhandler.h"
#include "stm32f429xx.h"
#include <stdbool.h>
#include <stdint.h>

uint8_t OW_GPIO_Init(void) {
   static bool initialized = false;
   // Prevent multiple initialization
   if (initialized) {
      return ERROR_INIT;
   }
   // Set PD1 to Push-Pull
   GPIOD->OTYPER &= ~(uint32_t)GPIO_PIN_1;
   // Set PD1 to HIGH
   GPIOD->BSRR = GPIO_PIN_1;

   // Set PD0 to open-drain
   OW_GPIO_PD0_SetMode(OPEN_DRAIN);
   OW_GPIO_PD0_SetHigh();
   initialized = true;

   return EOK;
}

uint8_t OW_GPIO_PD0_SetMode(GPIOMode_t mode) {
   switch (mode) {
   case OPEN_DRAIN:
      GPIOD->OTYPER |= GPIO_PIN_0;
      break;

   case PUSH_PULL:
      GPIOD->OTYPER &= ~(uint32_t)GPIO_PIN_0;
      break;

   default:
      return ERROR_INVALID_GPIO_MODE;
   }
   return EOK;
}

uint8_t OW_GPIO_GetMode(uint8_t pin, uint8_t *mode) {
   // OTYPER = 1: open-drain; OTYPER = 0: push-pull
   if ((GPIOD->OTYPER & pin) != 0U) {
      *mode = OPEN_DRAIN;
   } else {
      *mode = PUSH_PULL;
   }
   return EOK;
}

void OW_GPIO_PD0_SetHigh(void) { GPIOD->BSRR = GPIO_PIN_0; }

void OW_GPIO_PD0_SetLow(void) { GPIOD->BSRR = (GPIO_PIN_0 << GPIO_CLR_MSK); }

uint8_t OW_GPIO_Read(uint8_t *status) {
   *status = (GPIOD->IDR) & GPIO_PIN_0;
   return EOK;
}
