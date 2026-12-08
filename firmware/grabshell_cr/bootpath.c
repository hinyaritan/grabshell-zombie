/* GRAB SHELL (GRAB-01) clean-room reimplementation — boot path.
 *
 * Faithful reproduction of the stock firmware's DFU entry sequence,
 * reverse-engineered from the v1.3.4 app dump (2026-11-28):
 *
 *   stock lib_bootloader_jump      @ 0x08003308
 *   stock lib_bootmagic_lite_user  @ 0x08003330
 *
 * Stock behaviour (instruction-traced):
 *   - Both functions first enable the PWR and BKP peripheral clocks
 *     (RCC_APB1ENR |= 0x18000000, i.e. PWREN|BKPEN).
 *   - lib_bootloader_jump: BKP_DR10 = 0x424C ('BL'), BKP_DR9 += 1,
 *     then NVIC_SystemReset(). The STM32duino bootloader sees the
 *     DR10 magic after reset and stays in DFU mode.
 *   - lib_bootmagic_lite_user (called via the bootmagic_lite override
 *     during keyboard setup, before normal key processing):
 *       BKP_DR10 = 0;
 *       if (BKP_DR7 == 0x55AA) { BKP_DR7 = 0; sleep 10ms; return; }
 *         // 0x55AA flag = "just returned from a DFU upload":
 *         // skip the bootmagic key check once so the board does
 *         // not loop straight back into DFU.
 *       sleep 10ms; matrix_scan(); sleep 30ms; matrix_scan();
 *       if (matrix row 1, column 5 is held) lib_bootloader_jump();
 *     The stock sleeps are chThdSleep(1000) / chThdSleep(3000) ticks;
 *     QMK's ChibiOS system tick is 100 kHz (CH_CFG_ST_FREQUENCY),
 *     so they are 10 ms / 30 ms. wait_ms() is used here so the timing
 *     does not depend on the tick configuration.
 *   - Unlike upstream QMK's bootmagic_lite, the stock version does
 *     NOT reset the EEPROM when the key is held. Reproduced as-is.
 *   - The bootmagic key position (row 1, col 5) matches the stock
 *     disassembly (matrix_get_row(1), bit 5) and the PR config.h
 *     BOOTMAGIC_LITE_ROW/COLUMN defines. Corrected 2026-12-07:
 *     it is the physical T-position key (PB0-drive x PA0-sense),
 *     NOT Esc. Esc is logical (0,0) = PB0 x PC5, checked only by
 *     the bootloader's config-record scan.
 */
#include "quantum.h"
#include "bootloader.h"

/* STM32F103 peripheral registers, addressed exactly as the stock
 * code does (RCC base 0x40021000, BKP base 0x40006C00; BKP data
 * registers indexed from the base, DRn at byte offset 4*n). */
#define CR_RCC_APB1ENR (*(volatile uint32_t *)0x4002101CU)
#define CR_BKP ((volatile uint32_t *)0x40006C00U)

#define CR_BKP_MAGIC_BOOTLOADER 0x424CU /* 'BL' -> stay in DFU after reset */
#define CR_BKP_FLAG_JUST_UPLOADED 0x55AAU

static void cr_bkp_clock_enable(void) {
    CR_RCC_APB1ENR |= 0x18000000U; /* PWREN | BKPEN */
}

/* Reproduction of stock lib_bootloader_jump (0x08003308). */
void bootloader_jump(void) {
    cr_bkp_clock_enable();
    CR_BKP[10] = CR_BKP_MAGIC_BOOTLOADER;
    CR_BKP[9] = CR_BKP[9] + 1; /* boot counter, as stock does */
    NVIC_SystemReset();
    __builtin_unreachable();
}

/* Reproduction of the stock reset-to-app function (0x0800338c,
 * the library's mcu_reset equivalent), found by the 2026-11-29
 * double-check: it writes the JUST_UPLOADED magic so the bootloader
 * boots the app immediately, and sets the DR7 flag so the next
 * boot's bootmagic_lite skips the key check once. Without this
 * override, QMK's default mcu_reset would not set DR7 and the
 * post-reset boot would behave subtly differently from stock. */
void mcu_reset(void) {
    cr_bkp_clock_enable();
    CR_BKP[10] = 0x424DU; /* 'BM': RTC_BOOTLOADER_JUST_UPLOADED */
    CR_BKP[9]  = CR_BKP[9] + 1;
    CR_BKP[7]  = CR_BKP_FLAG_JUST_UPLOADED;
    NVIC_SystemReset();
    __builtin_unreachable();
}

/* Reproduction of stock lib_bootmagic_lite_user (0x08003330),
 * reached through QMK's bootmagic_lite() call during keyboard setup. */
void bootmagic_lite(void) {
    cr_bkp_clock_enable();
    CR_BKP[10] = 0;
    if (CR_BKP[7] == CR_BKP_FLAG_JUST_UPLOADED) {
        CR_BKP[7] = 0;
        wait_ms(10);
        return;
    }
    wait_ms(10);
    matrix_scan();
    wait_ms(30);
    matrix_scan();
    if (matrix_get_row(BOOTMAGIC_LITE_ROW) & (1U << BOOTMAGIC_LITE_COLUMN)) {
        bootloader_jump();
    }
}
