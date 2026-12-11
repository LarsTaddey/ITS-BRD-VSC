/**
 * @file errorhandler.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Interface for centralized error handling
 *
 * Defines error codes, error handling functions and macros used for error
 * propagation throughout the application
 */

#ifndef ERRORHANDLER_H
#define ERRORHANDLER_H

// NOLINTBEGIN(readability-identifier-naming)

#include <stdint.h>
#define RETURN_IF_ERROR(error)                                                 \
   do {                                                                        \
      uint8_t error_ = (error);                                                \
      if (error_ != EOK)                                                       \
         return error_;                                                        \
   } while (0)

/**
 * @brief Processes an error that has occured
 *
 * Performs central error handling for the passed error code
 *
 * @param error Error code, that needs to be processed
 */
void ErrorHandler_Handle(uint8_t error);

typedef enum {
   EOK = 0,
   ERROR_INIT,
   ERROR_INVALID_ARGUMENT,
   ERROR_INVALID_GPIO_MODE,
   ERROR_INVALID_GPIO_PIN,
   ERROR_TIMER_NOT_RUNNING,
   ERROR_DELAY_TOO_LONG,
   ERROR_OW_NO_PRESENCE,
   ERROR_OW_BUS_STUCK_LOW,
   ERROR_OW_NO_DEVICE,
   ERROR_OW_SEARCH_FAILED,
   ERROR_DS18B20_CRC_INVALID,
   ERROR_DS18B20_SENSOR_NOT_FOUND,
} ErrorCode_t;

// NOLINTEND(readability-identifier-naming)
#endif