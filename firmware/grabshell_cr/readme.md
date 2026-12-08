# GRAB SHELL clean-room reimplementation

Rebuilding the GRAB-01 firmware from scratch on QMK 0.23.x, using the
hardware/behaviour specification excavated from the stock v1.3.4
firmware dump and public sources. No stock or PR library code is
linked; behaviour is re-implemented from the traced specification.

## Building

This is a standard QMK keyboard folder. You need QMK firmware
**0.23.0** (0.24+ removed the legacy I2C API this code uses):

1. Place this folder at `keyboards/grabshell_cr` in a QMK 0.23.0
   checkout (copy or symlink).
2. Build: `qmk compile -kb grabshell_cr -km default`
   (or `-km dvorak`).
3. The resulting `.bin` is the app-region image (flashed at
   0x08002000 via DFU). Flashing and recovery procedures are in
   the repository's `docs/backup-and-restore.md`; read
   [BRICK-DECISION-TREE.md](BRICK-DECISION-TREE.md) first.

Notes:

- The custom linker script in `ld/` is part of the build: it pins
  the bootloader configuration record at 0x0800F000 (see Safety
  below). Do not move or rename it.
- Any arm-none-eabi toolchain supported by QMK 0.23 can build
  this. Matching the stock firmware's build fingerprint
  (GCC 10.1 etc.) is a separate topic, covered in the
  repository's `docs/build-environment.md`.

## Project rules (set by the user, 2026-11-29)

- **The final reference is the product binary** (the stock v1.3.4
  dump). Material from QMK PR #22892 — including its attached
  `lib/user_lib.a` — is a different revision from the product library
  (proven by debug-string differences) and may be used only as a
  hint/reference (names, structure, hardware facts). The goal is
  never to reproduce the PR build.
- **Top priority is the boot-to-DFU-jump path**: everything from
  reset through the matrix scan, the bootmagic key check, and the
  jump (plus the mcu_reset path) must match the product binary's
  behaviour.
  If that path is perfect, imperfections elsewhere are survivable.
  The PR-era naming of this path (lib_bootmagic_lite_user etc.) is
  a guide; the product binary's code is the specification.
- **Every difference from the product must be known, enumerated,
  and intentional** (user, 2026-11-29). "Functionally equivalent"
  is acceptable only when the exact difference is understood and
  recorded — verify at byte level wherever the product's layout is
  known (this rule caught a byte-swapped remap table in the first
  build verification, CR-BUILD-VERIFY-2026-11-29).

## Status

- [x] Boot path (init -> bootmagic key check -> DFU jump) traced at instruction
      level from the stock binary and reproduced in `bootpath.c`.
      Verified 2026-11-28: compiled with the GCC 10.1 toolchain, the
      instruction sequence matches the stock functions
      (lib_bootloader_jump / lib_bootmagic_lite_user) step for step;
      the only difference is address encoding (compiler picks a
      0x40006000 page base + wide offsets where the stock used the
      0x40006C00 BKP base + short offsets; same target addresses).
      Full integration build achieved 2026-11-29 (see below).
- [x] Matrix scanning — excavated from the product binary
      2026-11-29 and implemented in `matrix.c` (specification in
      MATRIX-SPEC.md): 13 driven columns × 6 sense rows, GPIO
      direct drive (no expanders), physical→logical remap table.
      The bootmagic entry position is physical PB0-drive × PA0-sense,
      logical (1,5), read from the debounced matrix. Corrected
      2026-12-07: (1,5) is the physical T-position key (KC_T / KC_Y
      in the user's Dvorak map), not Esc — Esc is logical (0,0) =
      PB0-drive × PC5-sense, checked by the bootloader, not the app. The product's
      anti-clone efuse gate in the reader is intentionally not
      reproduced (documented in MATRIX-SPEC.md).
- [ ] Pointing devices (PAW3205 trackball, analog joystick)
- [ ] Sensors (LSM6DS3 sleep/wake, LIS2MDL debug output)
- [x] RGB matrix (3x IS31FL3733 drivers, LED tables verified
      byte-identical to the product 2026-11-29; global effects
      only, no per-key reactive effects yet)
- [ ] Bluetooth module communication

## Boot path specification (traced 2026-11-28)

Call chain: reset -> QMK keyboard setup -> `bootmagic_lite()`
(overridden) -> stock `lib_bootmagic_lite_user` @ 0x08003330 ->
on key held -> stock `lib_bootloader_jump` @ 0x08003308.

- Entry key: matrix row 1, column 5 (physical T-position key —
  see the correction above; not Esc).
- Scan pattern: wait 10 ms, scan, wait 30 ms, scan, then test the key.
  (Stock sleeps are chThdSleep(1000)/(3000) ticks at a 100 kHz tick.)
- Guard: if BKP_DR7 == 0x55AA (set after a DFU upload), the check is
  skipped once and the flag is cleared, so the board boots normally
  after flashing instead of looping back into DFU.
- Jump: RCC_APB1ENR |= 0x18000000 (PWR+BKP clocks), BKP_DR10 =
  0x424C ('BL'), BKP_DR9 incremented (boot counter),
  NVIC_SystemReset(). The STM32duino bootloader in the first 8 KB
  reads the DR10 magic and stays in DFU.
- The stock bootmagic does not reset the EEPROM (upstream QMK does);
  reproduced faithfully.
- Reset-to-app path (found by the 2026-11-29 double-check): stock
  also has an mcu_reset equivalent at 0x0800338c that writes
  BKP_DR10 = 0x424D ('BM'), increments DR9, sets BKP_DR7 = 0x55AA
  (the flag bootmagic_lite checks), then resets. Reproduced in
  `bootpath.c` as `mcu_reset()` and verified instruction-for-
  instruction against the stock function.

## Safety

The DFU protocol itself lives entirely in the 8 KB STM32duino
bootloader, which app-region DFU writes cannot overwrite. The app
only cooperates by jumping. (The first flash and the immediate
DFU re-entry check were done on 2026-11-29; keep verifying DFU
re-entry immediately after every future flash.) The stock app
dump (SHA256 c31d9797...) is the recovery image for the app
region. Recovery conditions and known brick patterns are
summarised in [BRICK-DECISION-TREE.md](BRICK-DECISION-TREE.md)
(full experiment report: [REPORT.md](REPORT.md)).

## EEPROM and VIA customizations

VIA customizations live in the EEPROM emulation (flash-backed), not
in the firmware image. Their validity is gated by version checks
that run at boot: an eeconfig magic value, and a VIA magic derived
from the firmware's build date. Flashing a firmware whose build
differs — a different build date is enough — fails these checks,
and the EEPROM is re-initialised: customizations revert to the
keymap baked into the firmware. This is the product firmware's own
design, not a quirk of this reimplementation (the product's magic
values differ from upstream QMK, and two product builds from
different dates would erase each other's settings the same way).
Verified 2026-12-08 by source/binary analysis and on hardware:
builds from the same day do preserve customizations across
flashes; builds from different days do not.

Practical guidance: dump your keymap to a VIA JSON backup before
flashing, and restore it afterwards if needed (a Dvorak backup is
in `extras/dvorak`). An `EE_CLR` key, if you assign one, also
resets the EEPROM to the baked defaults; by default no key is
assigned `EE_CLR`, and bootmagic does not reset the EEPROM.

## No warranty

This firmware is provided with no warranty of any kind. It has
been verified on a single GRAB-01 unit only; other units may
behave differently. Flashing custom firmware always carries a
risk of leaving the device unbootable — read the brick decision
tree above before flashing, and keep a stock backup and a DFU
environment ready.
