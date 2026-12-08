/*
 * GRAB SHELL (grabshell_cr) — keyboard-level linker script override.
 *
 * QMK's platform.mk prefers <keyboard>/ld/$(MCU_LDSCRIPT).ld over the
 * board script, so this file replaces
 * platforms/chibios/boards/STM32_F103_STM32DUINO/ld/STM32F103x8_stm32duino.ld
 * (which only sets the two sizes below and INCLUDEs the common script).
 * The MEMORY map and REGION_ALIAS set are copied from
 * stm32duino_bootloader_common.ld with exactly two changes:
 *
 *   1. flash0 (the application image) now ENDS at 0x0800F000 instead
 *      of running to 0x08010000 (its length drops from 56k to 52k).
 *   2. A dedicated region "flash_config" reserves the final 1k block
 *      of the linker flash window, 0x0800F000-0x08010000, and the
 *      SECTIONS block at the bottom pins the bootloader config record
 *      (input section .bootloader_config, see grabshell_cr.c) at its
 *      start, 0x0800F000.
 *
 * Why 0x0800F000:
 *   - The stock STM32duino bootloader scans 0x08008000-0x08020000 for
 *     the config record (magics 0x075BCD15 / 0xF8A432EA); 0x0800F000
 *     is well inside that range and 4-byte aligned.
 *   - It sits at the TOP of the linker-visible flash window, so the
 *     record is as far as possible from the growing code/rodata mass
 *     that starts at 0x08002000 (the 2026-11-29 build ended near
 *     0x0800C560, leaving ~11k of headroom).
 *   - Because flash0 now ends where flash_config begins, firmware
 *     growth into the reserved block is a LINK ERROR ("section will
 *     not fit in region flash0"), not a silent displacement of the
 *     record. The record's address can therefore never drift again;
 *     it can only fail the build, loudly, before anything is flashed.
 *   - The QMK wear-leveling EEPROM backing store is placed by the
 *     ChibiOS EFL driver working backwards from the END of the
 *     physical 256k flash (near 0x0803F000), so reserving this block
 *     does not collide with it.
 *
 * If the firmware outgrows flash0, do NOT just move the record:
 * re-check the bootloader scan range and the EEPROM backing area
 * first, then adjust both regions here together.
 */

f103_flash_size = 64k;
f103_ram_size = 20k;

MEMORY
{
    flash0  : org = 0x08002000, len = 0xD000   /* app image, ends 0x0800F000 */
    flash_config : org = 0x0800F000, len = 0x1000 /* bootloader config record */
    flash1  : org = 0x00000000, len = 0
    flash2  : org = 0x00000000, len = 0
    flash3  : org = 0x00000000, len = 0
    flash4  : org = 0x00000000, len = 0
    flash5  : org = 0x00000000, len = 0
    flash6  : org = 0x00000000, len = 0
    flash7  : org = 0x00000000, len = 0
    ram0    : org = 0x20000000, len = f103_ram_size
    ram1    : org = 0x00000000, len = 0
    ram2    : org = 0x00000000, len = 0
    ram3    : org = 0x00000000, len = 0
    ram4    : org = 0x00000000, len = 0
    ram5    : org = 0x00000000, len = 0
    ram6    : org = 0x00000000, len = 0
    ram7    : org = 0x00000000, len = 0
}

/* For each data/text section two region are defined, a virtual region
   and a load region (_LMA suffix).*/

/* Flash region to be used for exception vectors.*/
REGION_ALIAS("VECTORS_FLASH", flash0);
REGION_ALIAS("VECTORS_FLASH_LMA", flash0);

/* Flash region to be used for constructors and destructors.*/
REGION_ALIAS("XTORS_FLASH", flash0);
REGION_ALIAS("XTORS_FLASH_LMA", flash0);

/* Flash region to be used for code text.*/
REGION_ALIAS("TEXT_FLASH", flash0);
REGION_ALIAS("TEXT_FLASH_LMA", flash0);

/* Flash region to be used for read only data.*/
REGION_ALIAS("RODATA_FLASH", flash0);
REGION_ALIAS("RODATA_FLASH_LMA", flash0);

/* Flash region to be used for various.*/
REGION_ALIAS("VARIOUS_FLASH", flash0);
REGION_ALIAS("VARIOUS_FLASH_LMA", flash0);

/* Flash region to be used for RAM(n) initialization data.*/
REGION_ALIAS("RAM_INIT_FLASH_LMA", flash0);

/* RAM region to be used for Main stack. This stack accommodates the processing
   of all exceptions and interrupts.*/
REGION_ALIAS("MAIN_STACK_RAM", ram0);

/* RAM region to be used for the process stack. This is the stack used by
   the main() function.*/
REGION_ALIAS("PROCESS_STACK_RAM", ram0);

/* RAM region to be used for data segment.*/
REGION_ALIAS("DATA_RAM", ram0);
REGION_ALIAS("DATA_RAM_LMA", flash0);

/* RAM region to be used for BSS segment.*/
REGION_ALIAS("BSS_RAM", ram0);

/* RAM region to be used for the default heap.*/
REGION_ALIAS("HEAP_RAM", ram0);

/* Generic rules inclusion.*/
INCLUDE rules.ld

/* Bootloader config record: pinned at the start of flash_config.
   KEEP() plus the C-side __attribute__((used)) make sure the record
   is never garbage-collected; the ASSERT makes a missing or resized
   record a link error instead of a silent boot-behaviour change. */
SECTIONS
{
    .bootloader_config 0x0800F000 :
    {
        KEEP(*(.bootloader_config))
        KEEP(*(.rodata.bootloader_config_record))
    } > flash_config
}

ASSERT(SIZEOF(.bootloader_config) == 24, "bootloader config record must be exactly 6 words (24 bytes) at 0x0800F000")
