/**
 * @file input.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

#define PIN_0 ((uint16_t)0x0001)
#define PIN_1 ((uint16_t)0x0002)
#define PIN_2 ((uint16_t)0x0004)

void button_read_s0(uint8_t *status);

void button_read_s1(uint8_t *status);

void button_read_s2(uint8_t *status);

#endif