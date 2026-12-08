/* GRAB-01 reimplementation: RGB matrix LED tables.
 *
 * This file contains ONLY data tables for QMK's RGB matrix subsystem
 * (IS31FL3733 x3). No initialization, scanning, or boot code lives
 * here; the tables are consumed by QMK's rgb_matrix driver.
 *
 * Provenance: the tables were taken from the keyboard definition in
 * QMK PR #22892 and then verified BYTE-IDENTICAL against the tables
 * stored in the stock product firmware v1.3.4 (g_is31_leds at
 * 0x0801145c, g_led_config at 0x080124fc in the stock image).
 * See analysis/LED-TABLE-VERIFY-2026-11-29.md.
 *
 * Known stock quirk, kept as-is: in the matrix map, LED index 65 is
 * assigned to two positions (row 3, columns 8 and 13) and LED 64 is
 * assigned to none. LED 64 still takes part in non-per-key effects
 * via its physical position entry. This is exactly how the product
 * shipped; changing it would be a deliberate deviation.
 */
#include "grabshell_cr.h"
#include "raw_hid.h"

#ifdef RGB_MATRIX_ENABLE

const is31_led PROGMEM g_is31_leds[RGB_MATRIX_LED_COUNT] = {
    {0, E_6, D_6, F_6}, {0, B_1, A_1, C_1}, {0, B_2, A_2, C_2}, {0, B_3, A_3, C_3}, {0, B_4, A_4, C_4}, {0, B_5, A_5, C_5},
    {1, K_1, J_1, L_1}, {1, K_2, J_2, L_2}, {1, K_3, J_3, L_3}, {1, H_3, G_3, I_3}, {1, H_2, G_2, I_2}, {1, H_1, G_1, I_1},
    {2, B_1, A_1, C_1}, {2, B_2, A_2, C_2}, {2, B_3, A_3, C_3}, {2, B_4, A_4, C_4}, {2, B_5, A_5, C_5}, {2, E_6, D_6, F_6},
    {0, H_6, G_6, I_6}, {0, E_1, D_1, F_1}, {0, E_2, D_2, F_2}, {0, E_3, D_3, F_3}, {0, E_4, D_4, F_4}, {0, E_5, D_5, F_5},
    {0, B_6, A_6, C_6}, {1, E_4, D_4, F_4}, {1, K_4, J_4, L_4}, {1, K_5, J_5, L_5}, {1, K_6, J_6, L_6}, {1, H_6, G_6, I_6},
    {1, H_5, G_5, I_5}, {1, H_4, G_4, I_4}, {1, B_4, A_4, C_4}, {2, B_6, A_6, C_6}, {2, E_1, D_1, F_1}, {2, E_2, D_2, F_2},
    {2, E_3, D_3, F_3}, {2, E_4, D_4, F_4}, {2, E_5, D_5, F_5}, {2, H_6, G_6, I_6}, {0, H_1, G_1, I_1}, {0, H_2, G_2, I_2},
    {0, H_3, G_3, I_3}, {0, H_4, G_4, I_4}, {0, H_5, G_5, I_5}, {1, E_3, D_3, F_3}, {1, K_8, J_8, L_8}, {1, K_9, J_9, L_9},
    {1, K_10, J_10, L_10}, {1, H_10, G_10, I_10}, {1, H_9, G_9, I_9}, {1, H_8, G_8, I_8}, {1, B_3, A_3, C_3}, {2, H_1, G_1, I_1},
    {2, H_2, G_2, I_2}, {2, H_3, G_3, I_3}, {2, H_4, G_4, I_4}, {2, H_5, G_5, I_5}, {0, K_1, J_1, L_1}, {0, K_2, J_2, L_2},
    {0, K_3, J_3, L_3}, {0, K_4, J_4, L_4}, {0, K_5, J_5, L_5}, {1, E_1, D_1, F_1}, {1, K_7, J_7, L_7}, {1, H_7, G_7, I_7},
    {1, B_1, A_1, C_1}, {2, K_1, J_1, L_1}, {2, K_2, J_2, L_2}, {2, K_3, J_3, L_3}, {2, K_4, J_4, L_4}, {2, K_5, J_5, L_5},
    {1, E_2, D_2, F_2}, {1, E_7, D_7, F_7}, {1, B_7, A_7, C_7}, {1, B_2, A_2, C_2}, {1, E_5, D_5, F_5}, {1, E_6, D_6, F_6},
    {1, E_9, D_9, F_9}, {1, E_10, D_10, F_10}, {1, E_8, D_8, F_8}, {1, B_10, A_10, C_10}, {1, B_9, A_9, C_9}, {1, B_8, A_8, C_8},
    {1, B_6, A_6, C_6}, {1, B_5, A_5, C_5},
};

led_config_t g_led_config = { {
    {   0,    1,    2,    3,    4,    5, NO_LED,    6,    7,    8, NO_LED,    9,   10,   11, NO_LED,   12,   13,   14,   15,   16,   17, NO_LED },
    {  18,   19,   20,   21,   22,   23,   24,   25,   26,   27,   28,   29,   30,   31,   32,   33,   34,   35,   36,   37,   38,   39 },
    {NO_LED,   40,   41,   42,   43,   44, NO_LED,   45,   46,   47,   48,   49,   50,   51,   52, NO_LED,   53,   54,   55,   56,   57, NO_LED },
    {NO_LED,   58,   59,   60,   61,   62, NO_LED,   63,   65, NO_LED, NO_LED, NO_LED, NO_LED,   65,   66, NO_LED,   67,   68,   69,   70,   71, NO_LED },
    {NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED,   72,   73, NO_LED, NO_LED, NO_LED, NO_LED,   74,   75, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED },
    {NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED,   76,   77,   78,   79,   80,   81,   82,   83,   84,   85, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED, NO_LED },
  }, {
    {5, 6}, {15, 3}, {25, 2}, {34, 1}, {44, 3}, {53, 5},
    {71, 28}, {81, 28}, {90, 28}, {134, 28}, {143, 28}, {152, 28},
    {171, 5}, {180, 3}, {189, 1}, {199, 2}, {208, 3}, {219, 15},
    {3, 12}, {14, 9}, {23, 9}, {33, 7}, {42, 9}, {51, 11},
    {59, 15}, {62, 37}, {73, 34}, {83, 34}, {93, 34}, {131, 34},
    {141, 34}, {152, 34}, {157, 37}, {164, 14}, {172, 10}, {181, 8},
    {190, 6}, {200, 7}, {210, 8}, {220, 11}, {12, 15}, {22, 14},
    {31, 13}, {40, 15}, {49, 17}, {67, 43}, {74, 40}, {85, 40},
    {95, 40}, {129, 40}, {139, 40}, {150, 40}, {156, 43}, {174, 16},
    {183, 14}, {192, 13}, {201, 14}, {211, 15}, {10, 21}, {20, 20},
    {30, 19}, {38, 21}, {47, 23}, {68, 48}, {80, 48}, {148, 48},
    {156, 48}, {175, 22}, {185, 20}, {193, 19}, {203, 20}, {213, 21},
    {68, 52}, {75, 53}, {149, 53}, {155, 52}, {69, 57}, {69, 61},
    {92, 60}, {102, 60}, {120, 60}, {130, 60}, {139, 60}, {148, 60},
    {155, 57}, {155, 61},
  }, {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1,
  } };
#endif // RGB_MATRIX_ENABLE

/* ------------------------------------------------------------------ */
/* Read-only flash dump backdoor (added 2026-11-29).                   */
/*                                                                     */
/* Purpose: recover the stock STM32duino bootloader (8 KB at           */
/* 0x08000000), which the bootloader's own DFU interface cannot read   */
/* back, plus a full-flash backup, without needing an SWD probe.       */
/*                                                                     */
/* Mechanism: VIA's raw HID dispatcher calls via_command_kb() before   */
/* anything else. We claim only packets starting with magic 0xD0 and   */
/* return false for everything else, so VIA behaviour is untouched.    */
/* The handler can ONLY read, and only from the flash array            */
/* (0x08000000-0x0803FFFF) and the option bytes (0x1FFFF800-           */
/* 0x1FFFF80F). There is no erase or write path in this code.          */
/*                                                                     */
/* Packet (32 bytes):                                                  */
/*   request : [0xD0, 0x01, addr LE32, len (1-24), ...]                */
/*   response: [0xD0, 0x01, addr LE32, len, data...]                   */
/*   len = 0 in the response means the range was rejected.             */
/* ------------------------------------------------------------------ */

#define FLASH_DUMP_MAGIC 0xD0
#define FLASH_DUMP_CMD_READ 0x01
#define FLASH_DUMP_CMD_CONFIG 0x02
#define FLASH_DUMP_MAX_CHUNK 24

extern const uint32_t bootloader_config_record[6]; /* defined below */

bool via_command_kb(uint8_t *data, uint8_t length) {
    if (length < 2 || data[0] != FLASH_DUMP_MAGIC) {
        return false;
    }
    if (data[1] == FLASH_DUMP_CMD_CONFIG) {
        /* Report the embedded bootloader config record (below).
         * This also serves as the live reference that keeps the
         * record from being linker-garbage-collected. */
        for (uint8_t i = 0; i < 24; i++) {
            data[2 + i] = ((const uint8_t *)bootloader_config_record)[i];
        }
        raw_hid_send(data, length);
        return true;
    }
    if (length < 7 || data[1] != FLASH_DUMP_CMD_READ) {
        return false;
    }
    uint32_t addr = (uint32_t)data[2] | ((uint32_t)data[3] << 8) | ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 24);
    uint8_t  len  = data[6];
    if (len > FLASH_DUMP_MAX_CHUNK) {
        len = FLASH_DUMP_MAX_CHUNK;
    }
    uint32_t end  = addr + len;
    bool     in_flash = (addr >= 0x08000000UL) && (end <= 0x08040000UL);
    bool     in_ob    = (addr >= 0x1FFFF800UL) && (end <= 0x1FFFF810UL);
    if (!in_flash && !in_ob) {
        data[6] = 0;
        raw_hid_send(data, length);
        return true;
    }
    const volatile uint8_t *src = (const volatile uint8_t *)addr;
    for (uint8_t i = 0; i < len; i++) {
        data[7 + i] = src[i];
    }
    data[6] = len;
    raw_hid_send(data, length);
    return true;
}

/* ------------------------------------------------------------------ */
/* Bootloader pin-configuration record (added 2026-11-29).             */
/*                                                                     */
/* The stock STM32duino bootloader does not hardcode its LED/button    */
/* pins. At boot it scans the application flash range                  */
/* 0x08008000-0x08020000 (4-byte steps) for a record identified by     */
/* two magics, and reads an input pin and an output pin from it        */
/* (see analysis in GPIO-ROLE-MAP.md). With those pins it performs     */
/* a one-point matrix scan during the boot decision: drive PB0,        */
/* read PC5 - the intersection is logical (0,0), the left Esc key;     */
/* holding it at power-on stays in DFU, and driving PB0 lights the     */
/* rear DFU lamp.                                                      */
/*                                                                     */
/* The stock firmware carries this record at 0x08012430. Our builds    */
/* never overwrote that area, so the behaviour survived by luck.       */
/* This copy makes it intentional: identical contents to the stock     */
/* record, placed inside our image (which ends well below              */
/* 0x08012430, so this is the first record the scan finds).            */
/*                                                                     */
/* Fields: { 1, MAGIC1, button_desc, MAGIC2, led_desc, 0x64 }          */
/* Pin descriptor = GPIO port base | pin number.                       */
/*   button: 0x40011005 = GPIOC pin 5  (matrix sense line 0)           */
/*   led:    0x40010c00 = GPIOB pin 0  (matrix drive column 1)         */
/*                                                                     */
/* Placement (fixed 2026-12-08, audit FINDINGS-AUDIT-2026-12-07 (c)1): */
/* this array lives in the dedicated input section ".bootloader_config" */
/* which the keyboard linker script (ld/STM32F103x8.ld) pins at        */
/* 0x0800F000, inside the bootloader scan range and inside the linker's */
/* flash window. The main flash region ends at that address, so if the */
/* firmware ever grows into the reserved block the link FAILS LOUDLY   */
/* instead of silently displacing the record. Do not move the record   */
/* back into ordinary .rodata: its address was previously link-order   */
/* dependent (measured 0x0800AF38 in the 42,352-byte build of          */
/* 2026-11-29 purely by chance).                                      */
/* ------------------------------------------------------------------ */

__attribute__((used, section(".bootloader_config"))) const uint32_t bootloader_config_record[6] = {
    0x00000001, /* version / flags, as in the stock record */
    0x075BCD15, /* magic 1 (123456789) */
    0x40011005, /* button: GPIOC pin 5 */
    0xF8A432EA, /* magic 2 */
    0x40010C00, /* led: GPIOB pin 0 */
    0x00000064, /* as in the stock record (semantics unknown) */
};
