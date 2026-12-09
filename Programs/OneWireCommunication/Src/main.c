/**
 ******************************************************************************
 * @file    main.c
 * @author
 * @brief
 ******************************************************************************
 */
/* Includes ------------------------------------------------------------------*/

#include "LCD_GUI.h"
#include "LCD_Touch.h"
#include "ds18b20.h"
#include "ds18b20_timings.h"
#include "error.h"
#include "fontsFLASH.h"
#include "init.h"
#include "input.h"
#include "lcd.h"
#include "led_output.h"
#include "timer.h"
#include <stdint.h>

typedef enum {
   STATE_IDLE,
   STATE_INIT,
   STATE_RESET_BUS,
   STATE_START_CONVERSION,
   STATE_WAIT_CONVERSION,
   STATE_READ_SENSOR,
   STATE_RELEASE_BUS,
   STATE_PROCESS_DATA,
   STATE_OUTPUT_DATA,
   STATE_ERROR,
} FSM_State_t;

typedef struct {
   FSM_State_t state;
   uint8_t sensor_index;
   uint32_t convert_start_time;
} FSM_t;

DS18B20_t sensors[SENSOR_COUNT_MAX];

FSM_t fsm = {.state = STATE_IDLE, .sensor_index = 0, .convert_start_time = 0};
uint8_t s0_status;

int main(void) {
   initITSboard();
   GUI_init(DEFAULT_BRIGHTNESS);
   TP_Init(false);
   if (!checkVersionFlashFonts()) {
      Error_Handler();
   }
   initTimer();
   DS18B20_Init();

   lcdPrintlnS("1-Wire Test");

   while (1) {

      switch (fsm.state) {

      case STATE_IDLE:
         led_idle_on();
         led_error_off();
         button_read_s0(&s0_status);
         if (!s0_status) {
            fsm.state = STATE_INIT;
         }

         break;
      case STATE_INIT:

         fsm.sensor_index = 0;

         fsm.state = STATE_RESET_BUS;
         break;

      case STATE_RESET_BUS:
         // if (OW_Reset() != EOK) {
         //    fsm.state = STATE_ERROR;
         //    break;
         // }

         fsm.state = STATE_START_CONVERSION;

         break;

      case STATE_START_CONVERSION:
         // Skip ROM: 0xCC
         // Convert T: 0x44

         // OW_WriteByte(0xCC);
         // OW_WriteByte(0x44);

         // Strong-Pull-up needs to be activated within 10us after Convert T!

         // OW_GPIO_PD0_SetHigh();
         // OW_GPIO_PD0_SetMode(PUSH_PULL);
         fsm.convert_start_time = getTimeStamp();
         fsm.state = STATE_WAIT_CONVERSION;
         break;

      case STATE_WAIT_CONVERSION:
         if ((getTimeStamp() - fsm.convert_start_time) >=
             CONVERSION_12Bit_MAX_TIME_US) {
            fsm.state = STATE_RELEASE_BUS;
         }

         break;

      case STATE_RELEASE_BUS:
         // ODR of PD0 needs to stay high
         // Only then back to open-drain

         // OW_GPIO_PD0_SetHigh();
         // OW_GPIO_PD0_SetMode(OPEN_DRAIN);

         // fsm.sensor_index = 0;

         fsm.state = STATE_READ_SENSOR;

         break;

      case STATE_READ_SENSOR:
         // if (DS18B20_ReadScratchpad(&sensors[fsm.sensor_index]) == EOK) {
         //    ++fsm.sensor_index;

         //    if (fsm.sensor_index >= SENSOR_COUNT) {
         //       fsm.state = STATE_PROCESS_DATA;
         //    }
         // } else {
         //    fsm.state = STATE_ERROR;
         // }
         fsm.state = STATE_PROCESS_DATA;
         break;

      case STATE_PROCESS_DATA:
         // Check if all sensor data could be converted
         // for (uint8_t i = 0; i < SENSOR_COUNT; ++i) {
         //    if (DS18B20_ConvertTemperature(&sensors[i]) != EOK) {
         //       fsm.state = STATE_ERROR;
         //       break;
         //    }
         // }
         fsm.state = STATE_OUTPUT_DATA;

         break;

      case STATE_OUTPUT_DATA:
         // Print temperature values
         // UART or LCD
         fsm.state = STATE_IDLE;

         break;

      case STATE_ERROR:
         led_error_on();

         break;

      default:
         fsm.state = STATE_ERROR;

         break;
      }
   }
}

// EOF
