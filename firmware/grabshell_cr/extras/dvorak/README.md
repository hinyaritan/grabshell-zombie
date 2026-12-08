# Dvorak customization (optional extra)

`dvorak-via-keymap-2026-11-28.json` is the maintainer's personal Dvorak
keymap, dumped from his own GrabShell via the VIA protocol on 2026-11-28
after he converted layer 0 to Dvorak. It is a raw dynamic-keymap dump:
4 layers × 132 positions, keycodes as decimal numbers, exactly as read
from the device. The file is provided unmodified (SHA256
`c4f6c9700a01ac05b7c2c515c03aa93b4a9241d07f33dfae31ee44f3ce489b50`).

This is **not** the firmware default. The public firmware ships with the
stock (factory QWERTY) keymap as its baked-in initial values
(`keymaps/stock/`). This file is an optional extra for anyone who wants
to try the same Dvorak layout.

## How to apply

1. Connect the keyboard and open VIA (https://usevia.app) — load the
   GrabShell keyboard definition if VIA asks for it.
2. Use VIA's keymap load feature (Save/Load) and select this JSON file.
   The layout is written to the keyboard's EEPROM (dynamic keymap) area.
3. To go back, load a stock keymap file the same way, or reset the
   EEPROM from VIA/QMK — the keyboard then falls back to the baked-in
   stock defaults.

Notes:

- Only layer 0 differs from the stock keymap (31 positions); layers
  1–3 are identical to stock.
- Because the customization lives in EEPROM, it survives firmware
  updates and overrides the baked-in defaults until the EEPROM is
  re-initialised.
