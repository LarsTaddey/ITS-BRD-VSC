/**
 * @file onewire_time.c
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Timing implementation for the 1-Wire communication protocol
 *
 * Implements microsecond delay function using the existing hardware timer
 *
 * Provides the microsecond timing required for the 1-Wire communication. Reset
 * pulses, read slots and write slots.
 */

#include "onewire_time.h"
#include "timer.h"
#include <stdint.h>

// NOLINTBEGIN(readability-identifier-length)
void delay_us(uint32_t us) {
   uint32_t start_time;
   uint32_t end_time;
   uint32_t required_ticks;
   if (us == 0U) {
      return;
   }
   required_ticks = us * TICKS_PER_US;
   start_time = getTimeStamp();
   do {
      end_time = getTimeStamp();
   } while ((end_time - start_time) < required_ticks);
}

// NOLINTEND(readability-identifier-length)