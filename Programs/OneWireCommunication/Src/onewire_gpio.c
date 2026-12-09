/**
 * @file onewire_gpio.c
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "onewire_gpio.h"
#include "errorhandler.h"
#include "stm32f429xx.h"
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>

uint8_t OW_GPIO_Init(void) {
   static bool initialized = false;
   // Prevent multiple initialization
   if (initialized) {
      return ERROR_INIT;
   }
   // Set PD1 to Push-Pull
   GPIOD->OTYPER &= ~(uint32_t)OW_GPIO_PIN_1;
   // Set PD1 to HIGH
   GPIOD->BSRR = OW_GPIO_PIN_1;

   // Set PD0 to open-drain
   OW_GPIO_PD0_SetMode(OPEN_DRAIN);
   OW_GPIO_PD0_SetHigh();
   initialized = true;

   return EOK;
}

uint8_t OW_GPIO_PD0_SetMode(GPIOMode_t mode) {
   switch (mode) {
   case OPEN_DRAIN:
      GPIOD->OTYPER |= OW_GPIO_PIN_0;
      break;

   case PUSH_PULL:
      GPIOD->OTYPER &= ~(uint32_t)OW_GPIO_PIN_0;
      break;

   default:
      return ERROR_INVALID_GPIO_MODE;
   }
   return EOK;
}

uint8_t OW_GPIO_GetMode(uint8_t pin, uint8_t *mode) {
   if (mode == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   // Only allow Pin 0 and Pin 1
   if ((pin != OW_GPIO_PIN_0) && (pin != OW_GPIO_PIN_1)) {
      return ERROR_INVALID_GPIO_PIN;
   }
   // OTYPER = 1: open-drain; OTYPER = 0: push-pull
   if ((GPIOD->OTYPER & pin) != 0U) {
      *mode = OPEN_DRAIN;
   } else {
      *mode = PUSH_PULL;
   }
   return EOK;
}

void OW_GPIO_PD0_SetHigh() { GPIOD->BSRR = OW_GPIO_PIN_0; }

void OW_GPIO_PD0_SetLow() { GPIOD->BSRR = (OW_GPIO_PIN_0 << OW_GPIO_CLR_MSK); }

uint8_t OW_GPIO_Read(uint8_t *status) {
   if (status == NULL) {
      return ERROR_INVALID_ARGUMENT;
   }
   *status = (GPIOD->IDR) & OW_GPIO_PIN_0;
   return EOK;
}
