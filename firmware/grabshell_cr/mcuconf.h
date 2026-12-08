/* GRAB-01 reimplementation: ChibiOS MCU configuration.
 *
 * Minimal by design: only I2C1 is assigned (PB6/PB7, the bus the
 * product uses for its LED drivers and sensors). The stock
 * configuration also assigned I2C2 and SPI2 for other subsystems;
 * those belong to later milestones and are deliberately NOT
 * assigned here.
 */

#pragma once

#include_next <mcuconf.h>

#undef STM32_I2C_USE_I2C1
#define STM32_I2C_USE_I2C1 TRUE
