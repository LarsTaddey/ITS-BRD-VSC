/**
 ******************************************************************************
 * @file    main.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Main application entry point
 * @version GSP_Aufgabe_4.1
 *
 * Initializes the application peripherals and software modules
 *
 * Manages the main application loop, including DS18B20 sensor detection,
 * temperature conversion, measurement and data handling
 ******************************************************************************
 */
/* Includes ------------------------------------------------------------------*/

#include "LCD_GUI.h"
#include "LCD_Touch.h"
#include "ds18b20.h"
#include "error.h"
#include "errorhandler.h"
#include "fontsFLASH.h"
#include "init.h"
#include "lcd.h"
#include "onewire.h"
#include "stm32f4xx_hal.h"
#include "timer.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SENSOR_COUNT_MAX 32U
// 2 decimal places
#define ROUNDING_FACTOR 100.0F
#define DELAY 1000U
#define TEXT_BUFFER 32U

uint8_t status;
uint8_t error_label = 0U;
DS18B20_t sensors[SENSOR_COUNT_MAX];
DS18B20_t found_sensors[SENSOR_COUNT_MAX] = {0U};
uint8_t sensor_count = 0U;
uint8_t found_sensor_count = 0U;
SearchState_t search = {0U};
// To check for different values to print
uint8_t labels_printed = 0U;
uint8_t displayed_rom[SENSOR_COUNT_MAX][ROM_BYTES] = {0U};
uint8_t displayed_sensor_count = 0U;
float displayed_temp[SENSOR_COUNT_MAX] = {UINT8_MAX};

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
int main(void) {
   initITSboard();
   GUI_init(DEFAULT_BRIGHTNESS);
   TP_Init(false);
   if (!checkVersionFlashFonts()) {
      Error_Handler();
   }
   initTimer();
   OW_Init();

   char buffer[TEXT_BUFFER];

   while (1) {
      // Set SearchState and array of new found sensors and found sensor count
      // back to zero before searching again
      memset(&search, 0, sizeof(search));
      memset(found_sensors, 0, sizeof(found_sensors));
      found_sensor_count = 0;

      // Search for sensors as long as the max count is not reached
      while (found_sensor_count < SENSOR_COUNT_MAX) {
         status =
             DS18B20_SearchROM(&search, found_sensors[found_sensor_count].rom);
         if (status != EOK) {
            if (error_label == 0U) {
               // Only refresh error label once per error
               ErrorHandler_Handle(status);
               error_label = 1U;
               displayed_sensor_count = 0U;
            }
            HAL_Delay(DELAY);
            continue;
         }
         ++found_sensor_count;
         // Check if all sensors on the bus are found
         if (search.last_device_flag == 1U) {
            error_label = 0U;
            break;
         }
      }
      // Copy array of found sensors in the actual sensor list
      memcpy(sensors, found_sensors, sizeof(found_sensors));
      sensor_count = found_sensor_count;

      DS18B20_ConverT(NULL);

      // Each sensors scratchpad has to be read per sensor
      // Then convert temperature from hex to decimal per sensor
      for (uint8_t i = 0; i < sensor_count; ++i) {
         DS18B20_ReadScratchpad(&sensors[i]);
         DS18B20_ConvertTemperature(&sensors[i]);
      }
      // Only refresh labels if sensor count changed
      if (sensor_count != displayed_sensor_count) {
         GUI_clear(WHITE);
         labels_printed = 0U;
      }
      for (uint8_t i = 0; i < sensor_count; ++i) {
         if (labels_printed == 0U) {
            lcdGotoXY(1, (2 * i) + 1);
            snprintf(buffer, sizeof(buffer), "DS18B20 [%d]", (i + 1));
            lcdPrintS(buffer);
         }
         // Only print sensor rom if the sensor array differs from the array
         // that contains the display sensors
         if ((labels_printed == 0U) ||
             (memcmp(displayed_rom[i], sensors[i].rom, ROM_BYTES) != 0)) {

            lcdGotoXY(1, (2 * i) + 2);
            for (uint8_t j = 0U; j < ROM_BYTES; ++j) {
               snprintf(buffer, sizeof(buffer), "%02X", sensors[i].rom[j]);
               lcdPrintS(buffer);
            }
            // Copy sensor array to the displayed sensor array
            memcpy(displayed_rom[i], sensors[i].rom, ROM_BYTES);
         }
         // Only refresh temperature if the value is different. This does not
         // happen per char. The whole float is refreshed
         if ((labels_printed == 0) ||
             // This creates some inaccuracy, because decimal places get cut and
             // not rounded
             (int32_t)(sensors[i].temperature * ROUNDING_FACTOR) !=
                 (int32_t)(displayed_temp[i] * ROUNDING_FACTOR)) {
            lcdGotoXY(1 + (ROM_BYTES * 2) + ROM_BYTES, (2 * i) + 2);
            snprintf(buffer, sizeof(buffer), "%.2f %s", sensors[i].temperature,
                     "C");
            lcdPrintS(buffer);
         }
      }
      labels_printed = 1;
      displayed_sensor_count = sensor_count;
      HAL_Delay(DELAY);
   }
}
// EOF
