## DS18B20 Temperature Measurements

# Overview
This projects implements a 1-Wire communication interface for DS18B20 temperature 
sensors using the STM32 NUCLEO-F429ZI board as microcontroller.

The sensors share a common 1-Wire-Bus. Their unique 64-bit ROM codes allow individual 
identifications and communication.

# Hardware
- Microcontroller: STM32 NUCLEO-F429ZI
- Temperature sensors: DS18B20
- Communication: 1-Wire
- DQ pin: PD0
- Pull-up pin: PD1
- Pull-up resistor 4,7kOhm

# Features
- 1-Wire communication using GPIO 
- ROM search to detect connected sensors
- Individual sensor addressing with Match ROM
- Simultaneous or single sensor temperature measureing using Skip ROM or Match ROM
- Scratchpad reading and CRC-8 validation
- Temperature conversion from hex to decimal and display
- Detection of connected and disconnected sensors
- Strong pull-up support for parasite-powered sensors
- Possibility to supply sensors with external power supply

# Software Structure
This project is divided in to several modules:

onewire_gpio: GPIO configuration and pin control
onwwire_time: Microsecond timing functions
onewire: 1-Wire protocol implementation
ds18b20: DS18B20 command, ROM search and temperature handling
errorhandler: Error handling
main: Application logic and measurement loop

To see exact structure of modules refer to Dokumentation/OneWireCommunication_Modulkonzept.png