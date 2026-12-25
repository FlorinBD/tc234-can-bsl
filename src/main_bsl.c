#include <stdint.h>

/* ============================================================================
 * 1. REGISTRE SISTEM, WATCHDOG & ENDINIT (TC234)
 * ============================================================================ */
#define SCU_WDTSCON0        (*(volatile uint32_t *)0xF00360F0U)
#define SCU_WDTSCON1        (*(volatile uint32_t *)0xF00360F4U)
#define SCU_WDTCPU0CON0     (*(volatile uint32_t *)0xF0036100U)
#define SCU_WDTCPU0CON1     (*(volatile uint32_t *)0xF0036104U)
#define SCU_SWRSTCON        (*(volatile uint32_t *)0xF0036060U)

/* ============================================================================
 * 2. REGISTRE PORT 14 & MULTICAN+ (TC234)
 * ============================================================================ */
#define P14_IOCR0           (*(volatile uint32_t *)0xF003B410U)
#define P14_PDR0            (*(volatile uint32_t *)0xF003B440U)

#define CAN_CLC             (*(volatile uint32_t *)0xF0018000U)
#define CAN_FDR             (*(volatile uint32_t *)0xF001800CU)
#define CAN_PANCTR          (*(volatile uint32_t *)0xF00181C4U)

#define CAN_NCR0            (*(volatile uint32_t *)0xF0018200U)
#define CAN_NPCR0           (*(volatile uint32_t *)0xF001820CU)
#define CAN_NBTR0           (*(volatile uint32_t *)0xF0018210U)

/* Folosim MO10, MO11, MO12 pentru a nu intra in conflict cu MO-urile BootROM */
/* MO10: Command RX (ID 0x100) */
#define CAN_MOFCR10         (*(volatile uint32_t *)0xF0019140U)
#define CAN_MODATAL10       (*(volatile uint32_t *)0xF0019148U)
#define CAN_MODATAH10       (*(volatile uint32_t *)0xF001914CU)
#define CAN_MOAMR10         (*(volatile uint32_t *)0xF0019154U)
#define CAN_MOAR10          (*(volatile uint32_t *)0xF0019158U)
#define CAN_MOCTR10         (*(volatile uint32_t *)0xF001915CU)

/* MO11: Response TX (ID 0x101) */
#define CAN_MOFCR11         (*(volatile uint32_t *)0xF0019160U)
#define CAN_MODATAL11       (*(volatile uint32_t *)0xF0019168U)
#define CAN_MODATAH11       (*(volatile uint32_t *)0xF001916CU)
#define CAN_MOAR11          (*(volatile uint32_t *)0xF0019178U)
#define CAN_MOCTR11         (*(volatile uint32_t *)0xF001917CU)

/* MO12: Burst Data Stream RX (ID 0x102) */
#define CAN_MOFCR12         (*(volatile uint32_t *)0xF0019180U)
#define CAN_MODATAL12       (*(volatile uint32_t *)0xF0019188U)
#define CAN_MODATAH12       (*(volatile uint32_t *)0xF001918CU)
#define CAN_MOAMR12         (*(volatile uint32_t *)0xF0019194U)
#define CAN_MOAR12          (*(volatile uint32_t *)0xF0019198U)
#define CAN_MOCTR12         (*(volatile uint32_t *)0xF001919CU)

/* ============================================================================
 * 3. REGISTRE FLASH, DFLASH & UCB PROTECTION (PMU0 / FSI - TC234)
 * ============================================================================ */
#define FLASH0_FSR          (*(volatile uint32_t *)0xF8002010U)
#define FLASH0_FCON         (*(volatile uint32_t *)0xF8002014U)
#define FLASH0_MARD         (*(volatile uint32_t *)0xF8002018U)
#define FLASH0_PROCONP      (*(volatile uint32_t *)0xF8002020U)
#define FLASH0_PROCOND      (*(volatile uint32_t *)0xF8002030U)
#define FLASH0_PROCONDBG    (*(volatile uint32_t *)0xF8002034U)

#define FLASH_CMD_BASE      0xAF000000U
#define UCB_START_ADDR      0xAF100000U

#define FLASH_REG_553C      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x553CU))
#define FLASH_REG_5554      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x5554U))
#define FLASH_REG_55F0      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x55F0U))
#define FLASH_REG_55F4      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x55F4U))
#define FLASH_REG_AA50      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAA50U))
#define FLASH_REG_AA58      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAA58U))
#define FLASH_REG_AAA8      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAAA8U))

#define FSR_PBUSY           (1U << 0)
#define FSR_FABUSY          (1U << 1)
#define FSR_PFPAGE          (1U << 6)
#define FSR_DFPAGE          (1U << 7)
#define FSR_OPER            (1U << 10)
#define FSR_SQER            (1U << 11)
#define FSR_PROER           (1U << 12)

/* ============================================================================
 * 4. ADMINISTRARE WATCHDOG & ENDINIT (LOCAL)
 * ============================================================================ */
static void wdt_modify_con0(volatile uint32_t *con0, uint32_t endinit_val) {
    uint32_t reg = *con0;
    uint32_t passwd = (reg & 0x0000FFFCU);
    if (reg & 0x00000001U) {
        passwd |= 0x00000002U;
    }
    *con0 = (reg & 0xFFFF0000U) | passwd;
    *con0 = (reg & 0xFFFF0000U) | (passwd & ~0x00000003U) | 0x00000002U | (endinit_val & 0x1U);
    while ((*con0 & 0x00000002U) == 0U) {}
}

static void wdt_disable_all(void) {
    wdt_modify_con0(&SCU_WDTCPU0CON0, 0U);
    SCU_WDTCPU0CON1 |= (1U << 3);
    wdt_modify_con0(&SCU_WDTCPU0CON0, 1U);

    wdt_modify_con0(&SCU_WDTSCON0, 0U);
    SCU_WDTSCON1 |= (1U << 3);
    wdt_modify_con0(&SCU_WDTSCON0, 1U);
}

static inline void cpu_endinit_clear(void)    { wdt_modify_con0(&SCU_WDTCPU0CON0, 0U); }
static inline void cpu_endinit_set(void)      { wdt_modify_con0(&SCU_WDTCPU0CON0, 1U); }
static inline void safety_endinit_clear(void) { wdt_modify_con0(&SCU_WDTSCON0, 0U); }
static inline void safety_endinit_set(void)   { wdt_modify_con0(&SCU_WDTSCON0, 1U); }

/* ============================================================================
 * 5. RUTINE PFLASH, DFLASH & UCB UNLOCK (EXECUTATE DIN PSPR)
 * ============================================================================ */
static void flash_init_bsl(void) {
    /* Dezactiveaza trap-ul hardware la citirea paginilor DFlash sterse (TRAPDIS = bit 15) */
    FLASH0_MARD |= (1U << 15);
}

static uint32_t flash_wait_busy(void) {
    while (FLASH0_FSR & (FSR_PBUSY | FSR_FABUSY)) {
        __asm__ volatile ("nop");
    }
    if (FLASH0_FSR & (FSR_SQER | FSR_PROER | FSR_OPER)) {
        return FLASH0_FSR;
    }
    return 0U;
}

static void flash_clear_status(void) {
    FLASH_REG_5554 = 0xFAU;
    __asm__ volatile ("dsync");
}

static uint32_t flash_erase_sectors(uint32_t sector_addr, uint32_t count) {
    flash_clear_status();
    FLASH_REG_AA50 = sector_addr;
    FLASH_REG_AA58 = count;
    FLASH_REG_AAA8 = 0x80U;
    FLASH_REG_AAA8 = 0x50U;
    __asm__ volatile ("dsync");
    return flash_wait_busy();
}

static uint32_t flash_enter_page_mode(void) {
    flash_clear_status();
    FLASH_REG_5554 = 0x50U; /* PFlash Enter Page Mode */
    __asm__ volatile ("dsync");
    while ((FLASH0_FSR & FSR_PFPAGE) == 0U) {
        if (FLASH0_FSR & (FSR_SQER | FSR_PROER)) {
            return FLASH0_FSR;
        }
    }
    return 0U;
}

static uint32_t dflash_enter_page_mode(void) {
    flash_clear_status();
    FLASH_REG_5554 = 0x5DU; /* DFlash Enter Page Mode */
    __asm__ volatile ("dsync");
    while ((FLASH0_FSR & FSR_DFPAGE) == 0U) {
        if (FLASH0_FSR & (FSR_SQER | FSR_PROER)) {
            return FLASH0_FSR;
        }
    }
    return 0U;
}

static void flash_load_page_64bit(uint32_t data_low, uint32_t data_high) {
    FLASH_REG_55F0 = data_low;
    FLASH_REG_55F4 = data_high;
    __asm__ volatile ("dsync");
}

static uint32_t flash_write_page(uint32_t page_addr) {
    FLASH_REG_AA50 = page_addr;
    FLASH_REG_AA58 = 0x00U;
    FLASH_REG_AAA8 = 0xA0U;
    FLASH_REG_AAA8 = 0xAAU;
    __asm__ volatile ("dsync");
    return flash_wait_busy();
}

static uint32_t flash_disable_protection(uint32_t ucb_id, const uint32_t *pw) {
    flash_clear_status();
    FLASH_REG_553C = ucb_id;
    for (uint32_t i = 0U; i < 8U; i++) {
        FLASH_REG_553C = pw[i];
    }
    FLASH_REG_553C = 0x00000001U;
    __asm__ volatile ("dsync");
    return flash_wait_busy();
}

/* ============================================================================
 * 6. INITIALIZARE CAN PE P14.0/P14.1 (PASTRAND HARDWARE-UL BOOTROM)
 * ============================================================================ */
static void pan_cmd(uint32_t cmd, uint32_t arg1, uint32_t arg2) {
    while (CAN_PANCTR & (1U << 8)) {}
    CAN_PANCTR = cmd | (arg1 << 16) | (arg2 << 24);
    while (CAN_PANCTR & (1U << 8)) {}
}

static void can0_attach_bsl_objects(void) {
    /* BootROM a configurat deja P14.0/P14.1, CAN_CLC, CAN_FDR, CAN_NBTR0 si Node 0!
     * Nu resetam CAN_FDR/CAN_NBTR0 ca sa nu alteram ceasul/baudrate-ul autodetectat. */
    while (CAN_PANCTR & (1U << 8)) {}

    /* Aloca MO10 (CMD RX), MO11 (RESP TX), MO12 (BURST RX) in Lista 1 (Node 0) */
    pan_cmd(0x02U, 10U, 1U);
    pan_cmd(0x02U, 11U, 1U);
    pan_cmd(0x02U, 12U, 1U);

    /* MO10: Command RX (ID 0x100) */
    CAN_MOAMR10 = (0x7FFU << 18);
    CAN_MOAR10  = (1U << 30) | (0x100U << 18);
    CAN_MOFCR10 = (8U << 24);
    CAN_MOCTR10 = (1U << 21) | (1U << 23) | (1U << 20);

    /* MO11: Response TX (ID 0x101) */
    CAN_MOAR11  = (1U << 30) | (0x101U << 18);
    CAN_MOFCR11 = (8U << 24);
    CAN_MOCTR11 = (1U << 21) | (1U << 25) | (1U << 26) | (1U << 27);

    /* MO12: Burst Data Stream RX (ID 0x102) */
    CAN_MOAMR12 = (0x7FFU << 18);
    CAN_MOAR12  = (1U << 30) | (0x102U << 18);
    CAN_MOFCR12 = (8U << 24);
    CAN_MOCTR12 = (1U << 21) | (1U << 23) | (1U << 20);

    /* Asigura ca Node 0 este pornit (INIT=0, CCE=0) */
    CAN_NCR0 = 0x00000000U;
}

static void can0_send_response(uint32_t status_word, uint32_t data_word) {
    CAN_MODATAL11 = status_word;
    CAN_MODATAH11 = data_word;
    CAN_MOCTR11   = (1U << 24) | (1U << 19);
    while (CAN_MOCTR11 & (1U << 8)) {}
}

/* ============================================================================
 * 7. ENTRY POINT & BUCLA DE COMENZI BSL
 * ============================================================================ */
void __attribute__((noreturn, used)) bsl_main(void);

__asm__(
    ".section .text._start, \"ax\", @progbits\n"
    ".globl _start\n"
    ".type _start, @function\n"
    "_start:\n"
    "    movh.a %a10, 0x7003\n"
    "    lea    %a10, [%a10]-0x2100\n"
    "    j      bsl_main\n"
);

void __attribute__((noreturn, used)) bsl_main(void) {
    wdt_disable_all();
    flash_init_bsl();
    can0_attach_bsl_objects();

    /* Trimite "BSL Ready" (0x000000AA, v1.7) */
    can0_send_response(0x000000AAU, 0x00010007U);

    uint32_t target_addr     = 0x70000000U;
    uint32_t flash_page_addr = 0xA0000000U;

    while (1) {
        /* 1. Prioritate maxima pe MO12 (ID 0x102 - Burst Data Stream) */
        if (CAN_MOCTR12 & (1U << 3)) {
            uint32_t d_low  = CAN_MODATAL12;
            uint32_t d_high = CAN_MODATAH12;
            CAN_MOCTR12     = (1U << 3); /* Clear NEWDAT */

            *(volatile uint32_t *)target_addr        = d_low;
            *(volatile uint32_t *)(target_addr + 4U) = d_high;
            target_addr += 8U;
        }

        /* 2. Procesare comenzi pe MO10 (ID 0x100) */
        if (CAN_MOCTR10 & (1U << 3)) {
            uint32_t low  = CAN_MODATAL10;
            uint32_t high = CAN_MODATAH10;
            CAN_MOCTR10   = (1U << 3); /* Clear NEWDAT */

            uint8_t cmd   = (uint8_t)(low & 0xFFU);
            uint8_t arg1  = (uint8_t)((low >> 8) & 0xFFU);
            uint16_t arg2 = (uint16_t)((low >> 16) & 0xFFFFU);

            switch (cmd) {
                /* 0x01: READ32 (high = Addr) */
                case 0x01U: {
                    uint32_t val = *(volatile uint32_t *)high;
                    can0_send_response(0x00000001U, val);
                    break;
                }

                /* 0x02: SET_ADDR (high = Addr pentru WRITE32 sau Burst Stream) */
                case 0x02U: {
                    target_addr = high;
                    can0_send_response(0x00000002U, target_addr);
                    break;
                }

                /* 0x03: WRITE32 la target_addr (arg1: b0=CPU_ENDINIT, b1=SAFETY_ENDINIT) */
                case 0x03U: {
                    if (arg1 & 0x01U) { cpu_endinit_clear(); }
                    if (arg1 & 0x02U) { safety_endinit_clear(); }

                    *(volatile uint32_t *)target_addr = high;
                    __asm__ volatile ("dsync");

                    if (arg1 & 0x02U) { safety_endinit_set(); }
                    if (arg1 & 0x01U) { cpu_endinit_set(); }

                    can0_send_response(0x00000003U, *(volatile uint32_t *)target_addr);
                    break;
                }

                /* 0x04: FLASH_ERASE (arg1 = sector_count, high = start_addr PFlash/DFlash) */
                case 0x04U: {
                    if (high >= UCB_START_ADDR) {
                        can0_send_response(0x0000EE04U, 0xDEAD0001U);
                        break;
                    }
                    uint32_t err = flash_erase_sectors(high, (uint32_t)arg1);
                    can0_send_response((err == 0U) ? 0x00000004U : 0x0000EE04U, err);
                    break;
                }

                /* 0x05: FLASH_PAGE_START (high = PFlash page_addr aliniat la 256B) */
                case 0x05U: {
                    flash_page_addr = high;
                    uint32_t err = flash_enter_page_mode();
                    can0_send_response((err == 0U) ? 0x00000005U : 0x0000EE05U, err);
                    break;
                }

                /* 0x06: FLASH_PAGE_WRITE (arg2 = offset in DSPR de la 0x70000000, scrie 256B PFlash) */
                case 0x06U: {
                    const uint32_t *src = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    for (uint32_t i = 0U; i < 32U; i++) {
                        flash_load_page_64bit(src[i * 2U], src[i * 2U + 1U]);
                    }
                    uint32_t err = flash_write_page(flash_page_addr);
                    can0_send_response((err == 0U) ? 0x00000006U : 0x0000EE06U, err);
                    break;
                }

                /* 0x07: SYSTEM_RESET (high = 0x52535421) */
                case 0x07U: {
                    if (high == 0x52535421U) {
                        can0_send_response(0x00000007U, 0x00000000U);
                        safety_endinit_clear();
                        SCU_SWRSTCON = (1U << 1);
                        safety_endinit_set();
                        while (1) {}
                    }
                    break;
                }

                /* 0x08: GET_ADDR (returneaza pointerul curent target_addr dupa Burst Stream) */
                case 0x08U: {
                    can0_send_response(0x00000008U, target_addr);
                    break;
                }

                /* 0x09: FLASH_DISABLE_PROT (arg1 = ucb_id [0:PFlash, 1:DFlash, 2:DBG], arg2 = DSPR offset parola 32B) */
                case 0x09U: {
                    const uint32_t *pw = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    uint32_t err = flash_disable_protection((uint32_t)arg1, pw);
                    can0_send_response((err == 0U) ? 0x00000009U : 0x0000EE09U, err);
                    break;
                }

                /* 0x0A: DFLASH_PAGE_START (high = DFlash page_addr aliniat la 32B, ex. 0xAF000000) */
                case 0x0AU: {
                    if (high >= UCB_START_ADDR) {
                        can0_send_response(0x0000EE0AU, 0xDEAD0001U);
                        break;
                    }
                    flash_page_addr = high;
                    uint32_t err = dflash_enter_page_mode();
                    can0_send_response((err == 0U) ? 0x0000000AU : 0x0000EE0AU, err);
                    break;
                }

                /* 0x0B: DFLASH_PAGE_WRITE (arg2 = offset in DSPR de la 0x70000000, scrie 32B DFlash) */
                case 0x0BU: {
                    const uint32_t *src = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    for (uint32_t i = 0U; i < 4U; i++) {
                        flash_load_page_64bit(src[i * 2U], src[i * 2U + 1U]);
                    }
                    uint32_t err = flash_write_page(flash_page_addr);
                    can0_send_response((err == 0U) ? 0x0000000BU : 0x0000EE0BU, err);
                    break;
                }

                default:
                    can0_send_response(0x0000FFFFU, low);
                    break;
            }
        }
    }
}
