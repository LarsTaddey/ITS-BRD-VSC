/**
 * @file errorhandler.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef ERRORHANDLER_H
#define ERRORHANDLER_H

// NOLINTBEGIN(readability-identifier-naming)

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
   ERROR_DS18B20_CRC,
   ERROR_DS18B20_SENSOR_NOT_FOUND,
} ErrorCode_t;

typedef enum {
   ERROR_MODULE_MAIN,
   ERROR_MODULE_ONEWIRE,
   ERROR_MODULE_GPIO,
   ERROR_MODULE_DS18B20,
   ERROR_MODULE_TIMER,
} ErrorModule_t;

void ErrorHandler_Handle(ErrorCode_t error, ErrorModule_t module);

// NOLINTEND(readability-identifier-naming)
#endif