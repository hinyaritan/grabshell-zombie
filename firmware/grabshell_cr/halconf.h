/* GRAB-01 reimplementation: ChibiOS HAL configuration.
 *
 * Minimal by design: only I2C is enabled, because the RGB matrix
 * driver (IS31FL3733) is the first consumer of the I2C bus.
 * The stock keyboard's full configuration also enabled UART, SPI
 * and ADC for its other subsystems (BLE, trackball, joystick);
 * those belong to later milestones and are deliberately NOT
 * enabled here.
 */

#pragma once

#include_next <halconf.h>

#undef HAL_USE_I2C
#define HAL_USE_I2C TRUE
