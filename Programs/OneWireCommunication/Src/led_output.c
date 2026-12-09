/**
 * @file led_output.c
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "led_output.h"
#include "stm32f429xx.h"

void led_error_on(void) { GPIOD->BSRR = LED_ERROR_MSK; }

void led_error_off(void) { GPIOD->BSRR = (LED_ERROR_MSK << LED_CLR_MSK); }

void led_idle_on(void) { GPIOD->BSRR = LED_IDLE_MSK; }

void led_idle_off() { GPIOD->BSRR = (LED_IDLE_MSK << LED_CLR_MSK); }