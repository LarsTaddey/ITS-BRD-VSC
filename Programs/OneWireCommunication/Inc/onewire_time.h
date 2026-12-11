/**
 * @file onewire_time.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Timing interface for the 1-Wire communication protocol
 * Provides timing functions required for the accurate 1-Wire communication
 *
 * Uses the existing hardware timer to generate delays with microsecond
 * resolution
 */

#ifndef ONEWIRE_TIME_H
#define ONEWIRE_TIME_H

#include <stdint.h>

// NOLINTBEGIN(readability-identifier-length)

/**
 * @brief Creates a delay in microseconds (us)
 *
 * @param us Wanted delay in microseconds
 */
void delay_us(uint32_t us);

#endif

// NOLINTEND(readability-identifier-length)