# GRAB-01 matrix specification (excavated from the stock v1.3.4 binary)

All facts below were read from the stock firmware dump
(`grabshell-app-0x08002000-v134-dump.bin`, sha256 c31d9797…) — the
product binary is the reference; PR #22892 material was used only as
a naming guide.

## Scan architecture

- QMK-standard `matrix_scan` (stock 0x08008a80): loops over 22
  logical columns calling `matrix_read_rows_on_col(raw, col, mask)`,
  memcmp against the previous raw matrix, then `debounce(raw,
  matrix, 6, changed)`. A post-scan hook runs after debounce.
- The reader (stock `matrix_read_rows_on_col` 0x080032d4, with an
  identical twin inside the product library at 0x08002fd4) only acts
  on columns 0..12: **13 driven lines × 6 sense lines = 78 physical
  positions, 75 of them mapped** (see the remap table). The
  remaining logical positions are not switch inputs (the joystick
  scan writes into the same raw buffer during each column read).
- Before scanning, the reader checks `check_efuse()` (see below);
  if it fails, no column is ever driven and the matrix reads empty.

## Reader procedure (per driven column c, 0..12)

1. Drive the column pin HIGH: `GPIOx->BSRR = 1 << pin`.
2. Settle delay: `chSysPolledDelayX(0x438)` (1080 cycles).
3. Run the joystick scan into the same raw buffer.
4. For each sense line i (0..5): look up remap entry (below); if the
   entry is not (0xFF, 0xFF) and the sense pin's IDR bit is 1, set
   `raw[logical_row] |= 1 << logical_col`.
5. Drive the column pin LOW: `GPIOx->BRR = 1 << pin`; same delay.

Sense inputs are therefore active-high with the column driven high:
sense pins are inputs with pull-down (idle 0).

## Pins (compile-time tables in the product binary)

The pin tables are ordinary initialized globals (flash template at
0x08012448, copied to RAM 0x20000c14 by the standard startup), each
entry encoded as GPIO port base + pin number.

Driven columns (13), in scan order:
PC3, PB0, PB1, PC6, PC7, PC8, PC9, PA8, PA9, PA10, PA13, PA14, PA15

Sense rows (6), in scan order:
PC5, PA0, PA1, PA2, PA3, PC4

Note PA13/PA14 (SWD) are driven columns 10/11 — the product gives up
those debug pins as GPIO during normal operation.

## Physical → logical remap table (flash 0x080104e2)

Entry (sense i, driven c) = (logical row, logical col); `.` = no key.
Rows are sense lines 0..5, columns are driven lines 0..12.

```
i\c  0      1      2      3      4      5      6      7      8      9      10     11     12
0    (1,6)  (0,0)  (1,0)    .    (1,14) (0,20) (1,20)   .    (0,7)  (1,7)  (2,7)  (5,7)  (4,7)
1    (0,5)  (1,5)  (2,5)  (3,5)  (0,19) (1,19) (2,19) (3,19) (0,8)  (1,8)  (2,8)  (5,9)  (3,7)
2    (0,4)  (1,4)  (2,4)  (3,4)  (0,18) (1,18) (2,18) (3,18) (0,9)  (1,9)  (2,9)  (5,10) (4,13)
3    (0,3)  (1,3)  (2,3)  (3,3)  (0,17) (1,17) (2,17) (3,17) (0,11) (1,11) (2,11) (5,11) (3,13)
4    (0,2)  (1,2)  (2,2)  (3,2)  (0,16) (1,16) (2,16) (3,16) (0,12) (1,12) (2,12) (5,12) (5,8)
5    (0,1)  (1,1)  (3,1)  (2,1)  (0,15) (1,15) (3,15) (2,15) (0,13) (1,13) (2,13) (5,13)   .
```

## Boot (DFU-entry) path — why it works from cold boot

Call order in the product binary:

1. Startup copies .data (including the pin tables) to RAM; the
   ChibiOS board/PAL initialisation configures the GPIO modes.
   No I2C expander or other peripheral is involved in the matrix,
   so nothing else needs to be awake.
2. A keyboard-init function (stock 0x08008990) runs several init
   helpers, then calls the `bootmagic_lite` wrapper (0x08008988),
   which calls the product `lib_bootmagic_lite_user` (0x08003330).
3. That function clears BKP DR10, honours the DR7 skip flag, sleeps
   10 ms, runs `matrix_scan`, sleeps 30 ms, runs `matrix_scan`
   again, and tests **logical row 1, bit 5** of the raw matrix.
4. The remap table maps logical (1,5) to **driven column 1 (PB0) ×
   sense line 1 (PA0)**. NOTE (corrected 2026-12-07): this is **not**
   the Esc key. Logical (1,5) holds KC_T in the stock QWERTY keymap
   (KC_Y in the user's Dvorak map — the same physical T position).
   The physical Esc key is logical (0,0) = driven PB0 × sense PC5,
   which is the intersection the *bootloader's* config-record check
   scans. Earlier revisions of this spec mislabelled (1,5) as "the
   physical Esc key"; the bootmagic entry key and the bootloader
   entry key are two different physical keys.
5. If set: `lib_bootloader_jump` writes BKP DR10 = 0x424C ('BL'),
   increments the DR9 boot counter, and resets into the
   STM32duino DFU bootloader.

## check_efuse — the license gate (deliberately NOT reproduced)

`check_efuse` (stock 0x08002d48) hashes the MCU's 96-bit unique ID
with three secret constants and compares it against a 16-byte value
stored in the EEPROM-emulation area; unless it matches, the matrix
reader never drives a column (the keyboard, including bootmagic,
sees no keys at all). This is an anti-clone measure, not a
functional part of the scan. The clean-room build omits it: on the
user's own unit the check passes anyway, and omitting it only
removes a failure mode. Recorded here so the difference from the
product binary is explicit and intentional.
