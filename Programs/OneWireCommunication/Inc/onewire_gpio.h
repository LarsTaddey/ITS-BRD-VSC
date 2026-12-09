/**
 * @file onewire_gpio.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef ONEWIRE_GPIO_H
#define ONEWIRE_GPIO_H

// NOLINTBEGIN(readability-identifier-naming)

#define OW_GPIO_PIN_0 (uint16_t)0x0001
#define OW_GPIO_PIN_1 (uint16_t)0x0002
#define OW_GPIO_CLR_MSK 16U
#define BITS_IN_BYTE 8U

#include <stdint.h>
typedef enum {
   OPEN_DRAIN,
   PUSH_PULL,
} GPIOMode_t;

/**
 * @brief Initialize PD0 (open-drain) and PD1 (push-pull)
 *
 * @return int
 */
uint8_t OW_GPIO_Init(void);

uint8_t OW_GPIO_PD0_SetMode(GPIOMode_t mode);

uint8_t OW_GPIO_GetMode(uint8_t pin, GPIOMode_t *mode);

void OW_GPIO_PD0_SetHigh(void);

void OW_GPIO_PD0_SetLow(void);

uint8_t OW_GPIO_Read(uint8_t *status);

// NOLINTEND(readability-identifier-naming)
#endif
