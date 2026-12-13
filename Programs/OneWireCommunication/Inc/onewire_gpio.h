/**
 * @file onewire_gpio.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief GPIO interface for the 1-Wire communication bus
 *
 * Provides functions for initializing and controlling the GPIO pins used by the
 * 1-Wire-Bus
 + Supports switching between open-drain and push-pull output modes, setting the
 bus level and reading the current bus state
 */

#ifndef ONEWIRE_GPIO_H
#define ONEWIRE_GPIO_H

// NOLINTBEGIN(readability-identifier-naming)

#include <stdint.h>

typedef enum {
   OPEN_DRAIN,
   PUSH_PULL,
} GPIOMode_t;

typedef enum {
   OW_DQ_PIN = 0x0001U,
   OW_PU_PIN = 0x0002U,
} GPIOPin_t;

typedef enum {
   PIN_STATE_LOW,
   PIN_STATE_HIGH,
} GPIOState_t;

/**
 * @brief Initializes the GPIO-Pins for 1-Wire communication
 * Configures PD0 as the 1-Wire data-pin and PD1 as the pull-up pin.
 * PD0 will be initialized in open-drain and PD1 in push-pull.
 * Can only be called once, to prevent overwrite of the states.

 * @return EOK on succesful initialization, otherwise an error-code
 */
uint8_t OW_GPIOD_Init(void);

/**
 * @brief Changes the mode of the 1-Wire data-pin
 * Allows switching between open-drain and push-pull mode for temperature and
 * scratchpad readings.
 *
 * @param pin GPIO pin to set the mode for (OQ_DQ_PIN or OW_PU_PIN)
 * @param mode new mode for GPIO output type. Can either bei OPEN_DRAIN or
 * PUSH_PULL

 * @return EOK on succesful configuration, otherwise an error-code
 */
uint8_t OW_GPIOD_SetMode(GPIOPin_t pin, GPIOMode_t mode);

/**
 * @brief Allows to read the current output type of the GPIO pin. Can be either
 * PIN 0 or PIN 1
 *
 * @param pin The pin to get the current output type of
 * @param mode Pointer to store read mode to
 * @return uint8_t EOK on succesful read, otherwise an error-code
 */
uint8_t OW_GPIOD_GetMode(uint8_t pin, GPIOMode_t *mode);

/**
 * @brief Sets the logical level of a GPIO pin on port D
 *
 * @param pin GPIO pin to configure
 * @param state Desired output state (PIN_STATE_LOW or PIN_STATE_HIGH)
 */
void OW_GPIOD_WritePin(GPIOPin_t pin, GPIOState_t state);

/**
 * @brief Reads the current logical level of a GPIO pin on port D
 *
 * @param pin GPIO pin to read
 * @param state The state to set the pin to (0 or 1)
 */
void OW_GPIOD_ReadPin(GPIOPin_t pin, GPIOState_t *state);

// NOLINTEND(readability-identifier-naming)
#endif
