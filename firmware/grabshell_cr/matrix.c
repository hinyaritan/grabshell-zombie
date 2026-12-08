/* GRAB-01 matrix implementation (clean room).
 *
 * Behaviour re-implemented from the specification excavated from
 * the stock v1.3.4 binary — see MATRIX-SPEC.md in this directory.
 * The product binary is the reference; no product or PR library
 * code is used.
 *
 * Structure mirrors the product: QMK-style scan loop over the 22
 * logical columns, a per-column reader that drives one of 13
 * column lines high, waits 1080 cycles, and reads 6 sense lines,
 * translating each physical position through a remap table into
 * the logical 6x22 matrix. matrix_get_row() returns the debounced
 * matrix, as in the product (its bootmagic checks the debounced
 * row, relying on the 10 ms + 30 ms scan spacing).
 *
 * The product's anti-clone efuse gate in front of the reader is
 * intentionally not reproduced (see MATRIX-SPEC.md).
 */
#include "quantum.h"
#include "debounce.h"
#include <string.h>

/* Pin encoding identical to the product's tables: GPIO port base
 * address plus pin number. Register offsets from the port base:
 * CRL 0x00, CRH 0x04, IDR 0x08, ODR 0x0C, BSRR 0x10, BRR 0x14. */
#define GB_PORT_A 0x40010800u
#define GB_PORT_B 0x40010C00u
#define GB_PORT_C 0x40011000u
#define PIN(base, n) ((base) + (n))

/* Driven columns, in scan order (product table, flash 0x08012448). */
static const uint32_t col_pins[13] = {
    PIN(GB_PORT_C, 3),  PIN(GB_PORT_B, 0),  PIN(GB_PORT_B, 1),
    PIN(GB_PORT_C, 6),  PIN(GB_PORT_C, 7),  PIN(GB_PORT_C, 8),
    PIN(GB_PORT_C, 9),  PIN(GB_PORT_A, 8),  PIN(GB_PORT_A, 9),
    PIN(GB_PORT_A, 10), PIN(GB_PORT_A, 13), PIN(GB_PORT_A, 14),
    PIN(GB_PORT_A, 15),
};

/* Sense rows, in scan order. */
static const uint32_t row_pins[6] = {
    PIN(GB_PORT_C, 5), PIN(GB_PORT_A, 0), PIN(GB_PORT_A, 1),
    PIN(GB_PORT_A, 2), PIN(GB_PORT_A, 3), PIN(GB_PORT_C, 4),
};

/* Physical (sense i, driven c) -> logical (row, col), stored as
 * byte pairs [row, col] in exactly the product's memory layout
 * (flash 0x080104e2); 0xFF, 0xFF = no key at that crossing. */
static const uint8_t remap[6][13][2] = {
    {{1, 6}, {0, 0}, {1, 0}, {0xFF, 0xFF}, {1, 14}, {0, 20}, {1, 20}, {0xFF, 0xFF}, {0, 7}, {1, 7}, {2, 7}, {5, 7}, {4, 7}},
    {{0, 5}, {1, 5}, {2, 5}, {3, 5}, {0, 19}, {1, 19}, {2, 19}, {3, 19}, {0, 8}, {1, 8}, {2, 8}, {5, 9}, {3, 7}},
    {{0, 4}, {1, 4}, {2, 4}, {3, 4}, {0, 18}, {1, 18}, {2, 18}, {3, 18}, {0, 9}, {1, 9}, {2, 9}, {5, 10}, {4, 13}},
    {{0, 3}, {1, 3}, {2, 3}, {3, 3}, {0, 17}, {1, 17}, {2, 17}, {3, 17}, {0, 11}, {1, 11}, {2, 11}, {5, 11}, {3, 13}},
    {{0, 2}, {1, 2}, {2, 2}, {3, 2}, {0, 16}, {1, 16}, {2, 16}, {3, 16}, {0, 12}, {1, 12}, {2, 12}, {5, 12}, {5, 8}},
    {{0, 1}, {1, 1}, {3, 1}, {2, 1}, {0, 15}, {1, 15}, {3, 15}, {2, 15}, {0, 13}, {1, 13}, {2, 13}, {5, 13}, {0xFF, 0xFF}},
};

static inline volatile uint32_t *pin_reg(uint32_t pin, uint32_t offset) {
    return (volatile uint32_t *)((pin & ~0xFu) + offset);
}

static inline void drive_high(uint32_t pin) {
    *pin_reg(pin, 0x10) = 1u << (pin & 0xF); /* BSRR */
}

static inline void drive_low(uint32_t pin) {
    *pin_reg(pin, 0x14) = 1u << (pin & 0xF); /* BRR */
}

static inline bool sense_read(uint32_t pin) {
    return ((*pin_reg(pin, 0x08) >> (pin & 0xF)) & 1u) != 0; /* IDR */
}

/* STM32F1 pin mode: 4-bit nibble in CRL (pins 0-7) or CRH (8-15). */
static void pin_mode(uint32_t pin, uint32_t nibble, bool odr_high) {
    uint32_t n = pin & 0xF;
    volatile uint32_t *cr = pin_reg(pin, n < 8 ? 0x00 : 0x04);
    uint32_t shift = (n & 7) * 4;
    *cr = (*cr & ~(0xFu << shift)) | (nibble << shift);
    if (odr_high) {
        *pin_reg(pin, 0x0C) |= 1u << n;
    } else {
        *pin_reg(pin, 0x0C) &= ~(1u << n);
    }
}

static void pins_init(void) {
    /* GPIOA/B/C clocks (RCC APB2ENR, IOPAEN|IOPBEN|IOPCEN). */
    *(volatile uint32_t *)0x40021018u |= (1u << 2) | (1u << 3) | (1u << 4);
    for (uint8_t c = 0; c < 13; c++) {
        pin_mode(col_pins[c], 0x1, false); /* output push-pull, 10 MHz */
        drive_low(col_pins[c]);
    }
    for (uint8_t r = 0; r < 6; r++) {
        pin_mode(row_pins[r], 0x8, false); /* input, pull-down */
    }
}

/* The product runs its joystick scan into the raw matrix during
 * each column read. Implemented by the pointing module later;
 * weak no-op for now. */
__attribute__((weak)) void user_joystick_scan(matrix_row_t raw[]) {
    (void)raw;
}

static void read_rows_on_col(matrix_row_t raw[], uint8_t col) {
    if (col >= 13) {
        return;
    }
    drive_high(col_pins[col]);
    chSysPolledDelayX(0x438); /* 1080 cycles, as in the product */
    user_joystick_scan(raw);
    for (uint8_t i = 0; i < 6; i++) {
        uint8_t logical_row = remap[i][col][0];
        uint8_t logical_col = remap[i][col][1];
        if (logical_row != 0xFF && logical_col != 0xFF && sense_read(row_pins[i])) {
            raw[logical_row] |= (matrix_row_t)1 << logical_col;
        }
    }
    drive_low(col_pins[col]);
    chSysPolledDelayX(0x438);
}

static matrix_row_t raw_matrix[MATRIX_ROWS];
static matrix_row_t debounced_matrix[MATRIX_ROWS];

__attribute__((weak)) void matrix_init_kb(void) {}
__attribute__((weak)) void matrix_init_user(void) {}
__attribute__((weak)) void matrix_scan_kb(void) {}
__attribute__((weak)) void matrix_scan_user(void) {}

void matrix_init(void) {
    pins_init();
    memset(raw_matrix, 0, sizeof(raw_matrix));
    memset(debounced_matrix, 0, sizeof(debounced_matrix));
    debounce_init(MATRIX_ROWS);
    matrix_init_kb();
    matrix_init_user();
}

uint8_t matrix_scan(void) {
    matrix_row_t new_raw[MATRIX_ROWS];
    memset(new_raw, 0, sizeof(new_raw));
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        read_rows_on_col(new_raw, col);
    }
    bool changed = memcmp(raw_matrix, new_raw, sizeof(raw_matrix)) != 0;
    if (changed) {
        memcpy(raw_matrix, new_raw, sizeof(raw_matrix));
    }
    bool debounced_changed = debounce(raw_matrix, debounced_matrix, MATRIX_ROWS, changed);
    matrix_scan_kb();
    matrix_scan_user();
    return debounced_changed ? 1 : 0;
}

matrix_row_t matrix_get_row(uint8_t row) {
    return debounced_matrix[row];
}

bool matrix_is_on(uint8_t row, uint8_t col) {
    return (debounced_matrix[row] & ((matrix_row_t)1 << col)) != 0;
}

bool matrix_is_modified(void) {
    return true;
}

void matrix_print(void) {}
