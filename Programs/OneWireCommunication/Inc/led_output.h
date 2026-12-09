/**
 * @file led_output.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef LED_OUTPUT_H
#define LED_OUTPUT_H

#define LED_ERROR_MSK ((uint16_t)0x0040)
#define LED_IDLE_MSK ((uint16_t)0x0080)
#define LED_CLR_MSK 16U


void led_error_on(void);

void led_error_off(void);

void led_idle_on(void);

void led_idle_off(void);

#endif