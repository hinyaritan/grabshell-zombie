# GRAB-01 clean-room reimplementation (work in progress)
# The custom linker script in ld/ is required: it pins the
# bootloader configuration record at 0x0800F000 (see readme.md).
MCU = STM32F103
BOOTLOADER = stm32duino

# Product configuration as identified from the stock firmware
# (2026-11-28): MIDI off, CONSOLE on, NKRO/EXTRAKEY/MOUSEKEY on.
MOUSEKEY_ENABLE = yes
EXTRAKEY_ENABLE = yes
NKRO_ENABLE = yes
CONSOLE_ENABLE = yes
COMMAND_ENABLE = no
MIDI_ENABLE = no
VIA_ENABLE = yes
DYNAMIC_MACRO_ENABLE = yes

# RGB matrix on IS31FL3733 x3 (LED tables in grabshell_cr.c, verified
# byte-identical to the stock firmware's tables 2026-11-29).
RGB_MATRIX_ENABLE = yes
RGB_MATRIX_DRIVER = is31fl3733

# The matrix is custom on this board; matrix.c is the full
# implementation excavated from the product binary (MATRIX-SPEC.md).
CUSTOM_MATRIX = yes

# EEPROM emulation: QMK's STM32F1 platform default is the
# wear-leveling driver backed by MCU flash, as in the product
# (sizes are set in config.h). Do not set EEPROM_DRIVER explicitly:
# the explicit branch in QMK 0.23 misses the include path.

SRC += bootpath.c matrix.c
