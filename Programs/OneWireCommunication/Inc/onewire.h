/**
 * @file onewire.h
 * @author
 * @brief
 * @version
 * @date 06.12.2026
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef ONEWIRE_H
#define ONEWIRE_H

#include <stdint.h>

#define OW_RETURN_IF_ERROR(error)                                              \
   do {                                                                        \
      uint8_t ow_status_ = (error);                                            \
      if (ow_status_ != EOK)                                                   \
         return ow_status_;                                                    \
   } while (0)

// NOLINTBEGIN(readability-identifier-naming)

/**
 * @brief
 *
 * @return uint8_t
 */
uint8_t OW_Init(void);

/**
 * @brief Detect reset pulse and presence
 *
 * @return int
 */

uint8_t OW_Reset(void);

/**
 * @brief Send/Write a single bit
 *
 * @return int
 */
uint8_t OW_Write0(void);

uint8_t OW_Write1(void);

uint8_t OW_WriteBit(uint8_t bit);

/**
 * @brief Send/Write a single byte
 *
 * @return int
 */
uint8_t OW_WriteByte(uint8_t byte);

/**
 * @brief Receive/Read a single bit
 *
 * @return int
 */
uint8_t OW_ReadBit(uint8_t *bit);

/**
 * @brief Receive/Read a single byte
 *
 * @return int
 */
uint8_t OW_ReadByte(uint8_t *byte);

/**
 * @brief Set GPIO to LOW
 *
 * @return int
 */
void OW_DriveLow(void);

/**
 * @brief Release GPIO
 *
 * @return int
 */
uint8_t OW_ReleaseBus(void);

// NOLINTEND(readability-identifier-naming)
#endif
