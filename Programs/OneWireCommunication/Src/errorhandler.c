/**
 * @file errorhandler.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Implementation of centralized error handling
 *
 * Implements the applications centralized error handling mechanism
 *
 * Processes error codes reported by the different software modules
 */

#include "errorhandler.h"
#include "LCD_GUI.h"
#include "lcd.h"
#include <stdint.h>
#include <stdio.h>

#define TEXT_BUFFER 64

void ErrorHandler_Handle(uint8_t error) {
   if (error == EOK) {
      return;
   }
   char text[TEXT_BUFFER];
   GUI_clear(WHITE);
   if (error == ERROR_OW_NO_PRESENCE) {

      snprintf(text, sizeof(text), "Error [%d]: No DS18B20 found", error);
   } else {
      snprintf(text, sizeof(text), "Error: %u\n", error);
   }
   lcdGotoXY(1, 1);
   lcdPrintS(text);
}