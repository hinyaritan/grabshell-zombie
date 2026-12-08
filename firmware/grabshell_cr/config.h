#pragma once

/* NOTE: config.h must contain only #defines — it is -include'd into
 * every translation unit, including the assembler-with-cpp pass for
 * the ChibiOS startup file. Including quantum.h here poisons the
 * assembly build (assembler chokes on C typedefs). */

/* USB identity of the real product (measured on hardware 2026-11-28).
 * The PR info.json carries template values (0x369B:0x0091); do not use. */
#define VENDOR_ID 0x4567
#define PRODUCT_ID 0x8888
#define DEVICE_VER 0x0134
#define MANUFACTURER "GRAB"
#define PRODUCT "GRAB-01"

/* Matrix geometry of the product. The physical matrix is scanned by
 * the custom matrix in matrix.c (excavated from the product binary;
 * see MATRIX-SPEC.md). Geometry and diode direction are product
 * facts. */
#define MATRIX_ROWS 6
#define MATRIX_COLS 22
#define DIODE_DIRECTION ROW2COL

/* Bootmagic key: row 1, column 5 of the logical matrix, confirmed
 * in the stock disassembly and the PR config.h. That position is
 * the physical T-position key (PB0-drive x PA0-sense) — NOT Esc
 * (corrected 2026-12-07; Esc is logical (0,0) = PB0 x PC5 and is
 * checked by the bootloader, not the app).
 * (undef: QMK pre-defines these as 0.) */
#undef BOOTMAGIC_LITE_ROW
#define BOOTMAGIC_LITE_ROW 1
#undef BOOTMAGIC_LITE_COLUMN
#define BOOTMAGIC_LITE_COLUMN 5

/* I2C1 at 400 kHz, as in the product configuration. */
#define I2C1_CLOCK_SPEED 400000
#define I2C1_DUTY_CYCLE FAST_DUTY_CYCLE_2

#define DYNAMIC_KEYMAP_LAYER_COUNT 4

/* Wear-leveling EEPROM emulation sizes, as in the product config. */
#define WEAR_LEVELING_LOGICAL_SIZE (2 * 1024)
#define WEAR_LEVELING_BACKING_SIZE (WEAR_LEVELING_LOGICAL_SIZE * 2)

/* RGB matrix: IS31FL3733 x3, configuration as in the product
 * (driver addresses and LED totals verified against the stock
 * firmware's tables, 2026-11-29). */
#define DRIVER_ADDR_1 0x53 // Left   (0b1010011)
#define DRIVER_ADDR_2 0x50 // Center (0b1010000)
#define DRIVER_ADDR_3 0x5C // Right  (0b1011100)
#define DRIVER_SYNC_1 0
#define DRIVER_SYNC_2 0
#define DRIVER_SYNC_3 0
#define DRIVER_COUNT 3
#define DRIVER_1_LED_TOTAL 23
#define DRIVER_2_LED_TOTAL 40
#define DRIVER_3_LED_TOTAL 23
#define RGB_MATRIX_LED_COUNT (DRIVER_1_LED_TOTAL + DRIVER_2_LED_TOTAL + DRIVER_3_LED_TOTAL)
#define RGB_MATRIX_LED_FLUSH_LIMIT 25
#define RGB_MATRIX_MAXIMUM_BRIGHTNESS 200
#define RGB_MATRIX_DEFAULT_VAL 180
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_CYCLE_ALL
#define ENABLE_RGB_MATRIX_SOLID_COLOR
#define ENABLE_RGB_MATRIX_ALPHAS_MODS
#define ENABLE_RGB_MATRIX_GRADIENT_UP_DOWN
#define ENABLE_RGB_MATRIX_GRADIENT_LEFT_RIGHT
#define ENABLE_RGB_MATRIX_BREATHING
#define ENABLE_RGB_MATRIX_BAND_SAT
#define ENABLE_RGB_MATRIX_BAND_VAL
#define ENABLE_RGB_MATRIX_BAND_SPIRAL_VAL
#define ENABLE_RGB_MATRIX_CYCLE_ALL
#define ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT
#define ENABLE_RGB_MATRIX_CYCLE_UP_DOWN
#define ENABLE_RGB_MATRIX_CYCLE_OUT_IN
#define ENABLE_RGB_MATRIX_CYCLE_OUT_IN_DUAL
