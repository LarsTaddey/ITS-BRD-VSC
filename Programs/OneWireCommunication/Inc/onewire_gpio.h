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

/**
 * @brief Initializes the GPIO-Pins for 1-Wire communication
 * Configures PD0 as the 1-Wire data-pin and PD1 as the pull-up pin.
 * PD0 will be initialized in open-drain and PD1 in push-pull.
 * Can only be called once, to prevent overwrite of the states.

 * @return EOK on succesful initialization, otherwise an error-code
 */
uint8_t OW_GPIO_Init(void);

/**
 * @brief Changes the mode of the 1-Wire data-pin
 * Allows switching between open-drain and push-pull mode for temperature and
 * scratchpad readings.
 *
 * @param mode new mode for GPIO output type. Can either bei OPEN_DRAIN or
 * PUSH_PULL

 * @return EOK on succesful configuration, otherwise an error-code
 */
uint8_t OW_GPIO_PD0_SetMode(GPIOMode_t mode);

/**
 * @brief Allows to read the current output type of the GPIO pin. Can be either
 * PIN 0 or PIN 1
 *
 * @param pin The pin to get the current output type of
 * @param mode Pointer to store read mode to
 * @return uint8_t EOK on succesful read, otherwise an error-code
 */
uint8_t OW_GPIO_GetMode(uint8_t pin, GPIOMode_t *mode);

/**
 * @brief Sets the data-pin to HIGH. If the output type of the pin is
 * Open-Drain, setting the pin to HIGH will release the bus. If the pins output
 * type is Push-Pull, the pin will be set to HIGH (1)
 */
void OW_GPIO_PD0_SetHigh(void);

/**
 * @brief Sets the data-pin to LOW. If the output type of the pin is Open-Drain,
 * setting the pin to LOW will pull the bus to LOW. If the pins output type is
 * Push-Pull, the pin will be set to LOW (0)
 */
void OW_GPIO_PD0_SetLow(void);

/**
 * @brief Reads the current logical level of the 1-Wire data-pin.
 *
 * @param status Pointer to the variable, where to save the read level (0 = LOW;
 * 1 = HIGH
 )
 * @return uint8_t EOK on succesful read, otherwise an error-code
 */
uint8_t OW_GPIO_Read(uint8_t *status);

// NOLINTEND(readability-identifier-naming)
#endif
