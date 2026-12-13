/**
 * @file onewire.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief Interface for the 1-Wire communication protocol
 *
 * Provides functions required to communicate with devices connected to a 1-Wire
 * bus
 *
 * Includes bus reset and presence detection, bit and byte transmission, as well
 * as CRC-8 calculation and verification
 */

#ifndef ONEWIRE_H
#define ONEWIRE_H

#include <stdint.h>

#define BITS_PER_BYTE 8U

// NOLINTBEGIN(readability-identifier-naming)

/**
 * @brief Initializes needed GPIO components
 *
 * @return uint8_t EOK on successful initialization, otherwise an error code
 */
uint8_t OW_Init(void);

/**
 * @brief Performs a 1-Wire-Reset and checks for sensor presence
 *
 * @return uint8_t EOK, if at least one sensor was detected, otherwise an error
 * code
 */
uint8_t OW_Reset(void);

/**
 * @brief Sends a single Bit over the 1-Wire-Bus following the 1-Wire protocol
 *
 * @param bit Bit to be transmitted (0 or 1)

 * @return uint8_t EOK, on sucessful transmission, otherwise an error code
 */
uint8_t OW_WriteBit(uint8_t bit);

/**
 * @brief Reads a single Bit from the 1-Wire-Bus following the 1-Wire protocol.
 *
 * @param bit Pointer to the variable where the read bit is saved to (0 or
 1)

 * @return uint8_t EOK, on sucessful read, otherwise an error code
 */
uint8_t OW_ReadBit(uint8_t *bit);

/**
 * @brief Sends a single Byte over the 1-Wire-Bus
 * LSB is send first.
 *
 * @param byte Byte to be send

 * @return uint8_t EOK on successful transmission, otherwise an error code
 */
uint8_t OW_WriteByte(uint8_t byte);

/**
 * @brief Read a single Byte from the 1-Wire-Bus
 * The received Bits are read LSB first
 *
 * @param byte Pointer to the variable in which the received byte is stored

* @return uint8_t EOK on sucessful read, otherwise an error code
 */
uint8_t OW_ReadByte(uint8_t *byte);

/**
 * @brief Pulls the 1-Wire-Bus to LOW. Bus needs to be in Open-Drain mode
 */
void OW_DriveLow(void);

/**
 * @brief Releases the 1-Wire-Bus. The bus needs to be in Open-Drain mode.
 *
 * @return uint8_t EOK on successful release of the bus, otherwise an error code
 */
uint8_t OW_ReleaseBus(void);

/**
 * @brief Reads the 1-Wire-Bus current level.
 *
 * @param bus_level Pointer to the variable in which the read level is stored
 */
void OW_ReadBus(uint8_t *bus_level);

/**
 * @brief Configures the 1-Wire bus pin as an open-drian output
 * In open-drain mode, the bus can be actively pulled low or be released
 * The external pull-up resistor pulls the bus to high
 *
 * @return uint8_t EOK on succesfull configuration, otherwise an error code
 */
uint8_t OW_Set_Bus_OpenDrain(void);

/**
 * @brief Configures the 1-Wire bus pin as an push-pull output
 * In push-pull mode, the microcontroller actively drives the bus high or low.
 * This mode is intended for the strong pull-up phase during parasite-powered
 * temperature conversion
 *
 * @return uint8_t EOK on successful configuration, otherwise an error code
 */
uint8_t OW_Set_Bus_PushPull(void);

// NOLINTEND(readability-identifier-naming)
#endif
