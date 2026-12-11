/**
 ******************************************************************************
 * @file    main.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Main application entry point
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
DS18B20_t new_sensors[SENSOR_COUNT_MAX] = {0U};
uint8_t sensor_count = 0U;
uint8_t new_sensor_count = 0U;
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
      memset(&search, 0, sizeof(search));
      memset(new_sensors, 0, sizeof(new_sensors));
      new_sensor_count = 0;

      while (new_sensor_count < SENSOR_COUNT_MAX) {
         status = DS18B20_SearchROM(&search, new_sensors[new_sensor_count].rom);
         if (status != EOK) {
            if (error_label == 0U) {
               ErrorHandler_Handle(status);
               error_label = 1U;
               displayed_sensor_count = 0U;
            }
            HAL_Delay(DELAY);
            continue;
         }
         ++new_sensor_count;
         if (search.last_device_flag == 1U) {
            error_label = 0U;
            break;
         }
      }

      memcpy(sensors, new_sensors, sizeof(new_sensors));
      sensor_count = new_sensor_count;

      DS18B20_ConverT(NULL);

      for (uint8_t i = 0; i < sensor_count; ++i) {
         DS18B20_ReadScratchpad(&sensors[i]);
         DS18B20_ConvertTemperature(&sensors[i]);
      }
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
         if ((labels_printed == 0U) ||
             (memcmp(displayed_rom[i], sensors[i].rom, ROM_BYTES) != 0)) {

            lcdGotoXY(1, (2 * i) + 2);
            for (uint8_t j = 0U; j < ROM_BYTES; ++j) {

               snprintf(buffer, sizeof(buffer), "%02X", sensors[i].rom[j]);
               lcdPrintS(buffer);
            }
            memcpy(displayed_rom[i], sensors[i].rom, ROM_BYTES);
         }
         if ((labels_printed == 0) ||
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
