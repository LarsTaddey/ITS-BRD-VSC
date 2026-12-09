/**
 * @file button_input.c
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "input.h"
#include "stm32f429xx.h"
#include <stdint.h>

void button_read_s0(uint8_t *status) { *status = GPIOF->IDR & PIN_0; }

void button_read_s1(uint8_t *status) { *status = GPIOF->IDR & PIN_1; }

void button_read_s2(uint8_t *status) { *status = GPIOF->IDR & PIN_2; }