/**
 * @file onewire_time.c
 * @author
 * @brief
 * @version
 * @date 08.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "onewire_time.h"
#include "errorhandler.h"
#include "timer.h"
#include <stdint.h>

// NOLINTBEGIN(readability-identifier-length)
uint8_t delay_us(uint32_t us) {
   uint32_t start_time;
   uint32_t end_time;

   uint64_t required_ticks;

   if (us == 0U) {
      return EOK;
   }

   // CEN = 1: Timer running; CEN = 0: Timmer not running
   if ((TIM2->CR1 & TIM_CR1_CEN) == 0U) {
      return ERROR_TIMER_NOT_RUNNING;
   }

   required_ticks = (uint64_t)us * TICKS_PER_US;
   if (required_ticks > UINT32_MAX) {
      return ERROR_DELAY_TOO_LONG;
   }

   start_time = getTimeStamp();

   do {
      end_time = getTimeStamp();
   } while ((end_time - start_time) < (uint32_t)required_ticks);

   return EOK;
}

// NOLINTEND(readability-identifier-length)