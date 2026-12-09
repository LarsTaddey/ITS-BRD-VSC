/**
 * @file errorhandler.c
 * @author
 * @brief
 * @version
 * @date 09.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "errorhandler.h"
#include "lcd.h"
#include <stdio.h>

#define TEXT_BUFFER 64

static ErrorCode_t last_error = EOK;
static ErrorModule_t last_error_module;

void ErrorHandler_Handle(ErrorCode_t error, ErrorModule_t module) {
   if (error == EOK) {
      return;
   }
   last_error = error;
   last_error_module = module;
   char text[TEXT_BUFFER];
   snprintf(text, sizeof(text), "%s%c\n%s%c", "Error: ", error,
            "In Module: ", module);
   lcdPrintS(text);
}