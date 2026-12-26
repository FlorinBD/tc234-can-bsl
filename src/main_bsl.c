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
 * 2. REGISTRE MULTICAN+ (TC234)
 * ============================================================================ */
#define CAN_CLC             (*(volatile uint32_t *)0xF0018000U)
#define CAN_NBTR1           (*(volatile uint32_t *)0xF0018310U)
#define CAN_NPCR1           (*(volatile uint32_t *)0xF001830CU)
#define P14_IOCR0           (*(volatile uint32_t *)0xF003B410U)
#define CAN_PANCTR          (*(volatile uint32_t *)0xF00181C4U)
#define CAN_NCR1            (*(volatile uint32_t *)0xF0018300U) /* Node 1: P14.0/P14.1 */

/* Layout MO: FCR 00, FGPR 04, IPR 08, AMR 0C, DATAL 10, DATAH 14, AR 18, CTR 1C */
#define MO_REG(n, off)      (*(volatile uint32_t *)(0xF0019000U + (n) * 0x20U + (off)))

/* MO0: Command RX (0x100), MO1: Response TX (0x101), MO2: Burst RX (0x102) */
#define CAN_MOFCR0          MO_REG(0U, 0x00U)
#define CAN_MOAMR0          MO_REG(0U, 0x0CU)
#define CAN_MODATAL0        MO_REG(0U, 0x10U)
#define CAN_MODATAH0        MO_REG(0U, 0x14U)
#define CAN_MOAR0           MO_REG(0U, 0x18U)
#define CAN_MOCTR0          MO_REG(0U, 0x1CU)

#define CAN_MOFCR1          MO_REG(1U, 0x00U)
#define CAN_MODATAL1        MO_REG(1U, 0x10U)
#define CAN_MODATAH1        MO_REG(1U, 0x14U)
#define CAN_MOAR1           MO_REG(1U, 0x18U)
#define CAN_MOCTR1          MO_REG(1U, 0x1CU)

#define CAN_MOFCR2          MO_REG(2U, 0x00U)
#define CAN_MOAMR2          MO_REG(2U, 0x0CU)
#define CAN_MODATAL2        MO_REG(2U, 0x10U)
#define CAN_MODATAH2        MO_REG(2U, 0x14U)
#define CAN_MOAR2           MO_REG(2U, 0x18U)
#define CAN_MOCTR2          MO_REG(2U, 0x1CU)

/* ============================================================================
 * 3. REGISTRE FLASH, DFLASH & UCB PROTECTION (PMU0 / FSI - TC234)
 * ============================================================================ */
#define FLASH0_FSR          (*(volatile uint32_t *)0xF8002010U)
#define FLASH0_MARP         (*(volatile uint32_t *)0xF80020A8U)
#define FLASH0_MARD         (*(volatile uint32_t *)0xF80020ACU)

#define FLASH_CMD_BASE      0xAF000000U
#define UCB_START_ADDR      0xAF100000U

#define FLASH_REG_553C      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x553CU))
#define FLASH_REG_5554      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x5554U))
#define FLASH_REG_55F0      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x55F0U))
#define FLASH_REG_55F4      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0x55F4U))
#define FLASH_REG_AA50      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAA50U))
#define FLASH_REG_AA58      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAA58U))
#define FLASH_REG_AAA8      (*(volatile uint32_t *)(FLASH_CMD_BASE + 0xAAA8U))

#define FSR_BUSY_MASK       0x0000001FU   /* FABUSY, D0BUSY, D1BUSY, P0BUSY, P1BUSY */
#define FSR_PFPAGE          (1U << 9)
#define FSR_DFPAGE          (1U << 10)
#define FSR_OPER            (1U << 11)
#define FSR_SQER            (1U << 12)
#define FSR_PROER           (1U << 13)
#define FSR_PVER            (1U << 25)
#define FSR_EVER            (1U << 26)
#define FSR_ERR_MASK        (FSR_OPER | FSR_SQER | FSR_PROER | FSR_PVER | FSR_EVER)

/* Zona rezervata pentru stiva + CSA (vezi linker script) */
#define RESERVED_START      0x70018000U
#define RESERVED_END        0x7001C000U

/* ============================================================================
 * 4. ADMINISTRARE WATCHDOG & ENDINIT (LOCAL)
 * ============================================================================ */
static void wdt_modify_con0(volatile uint32_t *con0, uint32_t endinit_val) {
    uint32_t reg  = *con0;
    uint32_t rel  = reg & 0xFFFF0000U;
    /* PW[7:2] se citesc inversate: trebuie re-inversate inainte de scriere */
    uint32_t pass = (reg & 0x0000FFFCU) ^ 0x000000FCU;

    if (reg & 0x00000002U) {                     /* LCK=1: password access */
        *con0 = rel | pass | 0x00000001U;        /* LCK=0, ENDINIT=1 */
    }
    *con0 = rel | pass | 0x00000002U | (endinit_val & 0x1U);   /* modify access */
    __asm__ volatile ("isync");
    while ((*con0 & 0x00000001U) != (endinit_val & 0x1U)) {}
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
 * 5. RUTINE PFLASH, DFLASH & UCB UNLOCK (EXECUTATE DIN PSPR 0xC0000000)
 * ============================================================================ */
static void flash_init_bsl(void) {
    /* Fara trap la erori ECC necorectabile (ex. pagini sterse):
     * MARP.TRAPDIS = PFlash, MARD.TRAPDIS = DFlash (bit 15).
     * Se deschid ambele ENDINIT, apoi se restaureaza. */
    cpu_endinit_clear();
    safety_endinit_clear();
    FLASH0_MARP |= (1U << 15);
    FLASH0_MARD |= (1U << 15);
    safety_endinit_set();
    cpu_endinit_set();
    __asm__ volatile ("dsync\n isync");
}

static uint32_t flash_wait_busy(void) {
    __asm__ volatile ("dsync");
    while (FLASH0_FSR & FSR_BUSY_MASK) {}
    uint32_t fsr = FLASH0_FSR;
    return (fsr & FSR_ERR_MASK) ? fsr : 0U;
}

static void flash_clear_status(void) {
    FLASH_REG_5554 = 0xFAU;
    __asm__ volatile ("dsync");
}

static uint32_t flash_erase_sectors(uint32_t sector_addr, uint32_t count) {
    flash_clear_status();
    safety_endinit_clear();
    FLASH_REG_AA50 = sector_addr;
    FLASH_REG_AA58 = count;
    FLASH_REG_AAA8 = 0x80U;
    FLASH_REG_AAA8 = 0x50U;
    __asm__ volatile ("dsync");
    safety_endinit_set();
    return flash_wait_busy();
}

static uint32_t flash_enter_mode(uint32_t cmd, uint32_t page_flag) {
    flash_clear_status();
    FLASH_REG_5554 = cmd;
    __asm__ volatile ("dsync");
    for (uint32_t t = 0U; t < 1000000U; t++) {
        uint32_t fsr = FLASH0_FSR;
        if (fsr & (FSR_SQER | FSR_PROER)) { return fsr; }
        if (fsr & page_flag) { return 0U; }
    }
    return FLASH0_FSR | 0x80000000U; /* timeout */
}

static uint32_t flash_enter_page_mode(void)  { return flash_enter_mode(0x50U, FSR_PFPAGE); }
static uint32_t dflash_enter_page_mode(void) { return flash_enter_mode(0x5DU, FSR_DFPAGE); }

static void flash_load_page_64bit(uint32_t data_low, uint32_t data_high) {
    FLASH_REG_55F0 = data_low;
    FLASH_REG_55F4 = data_high;
    __asm__ volatile ("dsync");
}

static uint32_t flash_write_page(uint32_t page_addr) {
    safety_endinit_clear();
    FLASH_REG_AA50 = page_addr;
    FLASH_REG_AA58 = 0x00U;
    FLASH_REG_AAA8 = 0xA0U;
    FLASH_REG_AAA8 = 0xAAU;
    __asm__ volatile ("dsync");
    safety_endinit_set();
    return flash_wait_busy();
}

static uint32_t flash_disable_protection(uint32_t ucb_id, const uint32_t *pw) {
    flash_clear_status();
    FLASH_REG_553C = ucb_id;
    for (uint32_t i = 0U; i < 8U; i++) {
        FLASH_REG_553C = pw[i];
    }
    __asm__ volatile ("dsync");
    return flash_wait_busy();
}

/* ============================================================================
 * 6. INITIALIZARE MESSAGE OBJECTS PE CAN NODE 0 (PASTRAND BAUDRATE & PLL)
 * ============================================================================ */
static void pan_cmd(uint32_t cmd, uint32_t arg1, uint32_t arg2) {
    while (CAN_PANCTR & (3U << 8)) {}            /* BUSY | RBUSY */
    CAN_PANCTR = cmd | (arg1 << 16) | (arg2 << 24);
    while (CAN_PANCTR & (3U << 8)) {}
}

/* Nu presupune ca BootROM-ul lasa modulul si pinii activi la iesire.
 * FDR, MCR si NBTR raman cele auto-detectate (nu sunt rescrise). */
static void can1_enable_module_and_pins(void) {
    if (CAN_CLC & (1U << 1)) {                   /* DISS: modul dezactivat */
        cpu_endinit_clear();
        CAN_CLC &= ~(1U << 0);                   /* DISR = 0 */
        cpu_endinit_set();
        while (CAN_CLC & (1U << 1)) {}
    }
    /* P14.0 = TXDCAN1 (push-pull alt5), P14.1 = RXDCAN1B (input pull-up) */
    P14_IOCR0 = (P14_IOCR0 & ~0x0000F8F8U) | (0x15U << 3) | (0x02U << 11);
    CAN_NPCR1 = (CAN_NPCR1 & ~0x7U) | 0x1U;      /* RXSEL = B */
}

static void can1_setup_bsl_objects(void) {
    can1_enable_module_and_pins();

    /* Reset toti bitii de control (inclusiv MSGVAL) inainte de reconfigurare */
    CAN_MOCTR0 = 0x0000FFFFU;
    CAN_MOCTR1 = 0x0000FFFFU;
    CAN_MOCTR2 = 0x0000FFFFU;

    /* Static allocate in Lista 2 = CAN Node 1 (lista = nod + 1) */
    pan_cmd(0x02U, 0U, 2U);
    pan_cmd(0x02U, 1U, 2U);
    pan_cmd(0x02U, 2U, 2U);

    /* MO0: Command RX (Standard ID 0x100) */
    CAN_MOFCR0 = (8U << 24);
    CAN_MOAMR0 = (1U << 29) | (0x7FFU << 18);    /* MIDE + masca 11 biti */
    CAN_MOAR0  = (1U << 30) | (0x100U << 18);
    CAN_MOCTR0 = (1U << 21) | (1U << 23);        /* MSGVAL, RXEN */

    /* MO1: Response TX (Standard ID 0x101) */
    CAN_MOFCR1 = (8U << 24);
    CAN_MOAR1  = (1U << 30) | (0x101U << 18);
    CAN_MOCTR1 = (1U << 21) | (1U << 25) | (1U << 26) | (1U << 27);

    /* MO2: Burst Data Stream RX (Standard ID 0x102) */
    CAN_MOFCR2 = (8U << 24);
    CAN_MOAMR2 = (1U << 29) | (0x7FFU << 18);
    CAN_MOAR2  = (1U << 30) | (0x102U << 18);
    CAN_MOCTR2 = (1U << 21) | (1U << 23);

    /* La pornire la rece BootROM-ul lasa TSEG pentru 40 MHz (20 TQ, 0x3Exx),
     * dar BSL-ul ruleaza cu 50 MHz: trecem la 25 TQ (0x7Fxx), acelasi prescaler. */
    uint32_t nbtr = CAN_NBTR1;
    if ((nbtr & 0xFF00U) == 0x3E00U) {
        CAN_NCR1 |= (1U << 0) | (1U << 6);       /* INIT + CCE */
        CAN_NBTR1 = (nbtr & 0xFFFF00FFU) | 0x7F00U;
    }

    /* Porneste Node 1: sterge INIT (bit 0) si CCE (bit 6), pastreaza restul */
    CAN_NCR1 &= ~((1U << 0) | (1U << 6));
}

static void can1_send_response(uint32_t status_word, uint32_t data_word) {
    CAN_MODATAL1 = status_word;
    CAN_MODATAH1 = data_word;
    CAN_MOCTR1   = (1U << 24) | (1U << 19);      /* TXRQ, NEWDAT */
    /* Timeout: nu bloca BSL-ul daca nimeni nu confirma cadrul (ACK) */
    for (uint32_t t = 0U; (t < 2000000U) && (CAN_MOCTR1 & (1U << 8)); t++) {}
}

static uint32_t is_reserved(uint32_t addr, uint32_t len) {
    if ((addr >> 28) == 0xDU) { addr = (addr & 0x0FFFFFFFU) | 0x70000000U; }
    return (addr < RESERVED_END) && (addr + len > RESERVED_START);
}

/* ============================================================================
 * 7. ENTRY POINT & BUCLA DE COMENZI BSL
 * ============================================================================ */
void __attribute__((noreturn, used)) bsl_main(void);
void __attribute__((noreturn, used)) bsl_trap(uint32_t cls, uint32_t tin);
static void __attribute__((noreturn)) bsl_loop(void);

/* Stiva + lista CSA. Fara CSA valid, primul CALL produce trap. */
__asm__(
    ".macro CPU_INIT\n"
    "    disable\n"
    "    movh.a %a10, hi:__stack_top\n"
    "    lea    %a10, [%a10] lo:__stack_top\n"
    "    mov    %d0, 0\n"
    "    mtcr   $pcxi, %d0\n"
    "    isync\n"
    "    movh   %d0, hi:__csa_begin\n"
    "    addi   %d0, %d0, lo:__csa_begin\n"
    "    movh   %d1, hi:__csa_end\n"
    "    addi   %d1, %d1, lo:__csa_end\n"
    "    mov    %d2, 0\n"                /* link catre zona urmatoare (0 = ultima) */
    "1:\n"                               /* construieste lista de la coada la cap */
    "    addi   %d1, %d1, -64\n"
    "    mov.a  %a2, %d1\n"
    "    st.w   [%a2]0, %d2\n"
    "    extr.u %d2, %d1, 6, 16\n"
    "    extr.u %d3, %d1, 28, 4\n"
    "    sh     %d3, %d3, 16\n"
    "    or     %d2, %d2, %d3\n"
    "    jne    %d1, %d0, 1b\n"
    "    dsync\n"
    "    mtcr   $fcx, %d2\n"
    "    isync\n"
    "    movh   %d1, hi:__csa_end\n"
    "    addi   %d1, %d1, lo:__csa_end\n"
    "    addi   %d1, %d1, -192\n"        /* LCX: pastreaza 3 CSA de rezerva */
    "    extr.u %d2, %d1, 6, 16\n"
    "    extr.u %d3, %d1, 28, 4\n"
    "    sh     %d3, %d3, 16\n"
    "    or     %d2, %d2, %d3\n"
    "    mtcr   $lcx, %d2\n"
    "    isync\n"
    ".endm\n"

    ".section .text._start, \"ax\", @progbits\n"
    ".globl _start\n"
    ".type _start, @function\n"
    "_start:\n"
    "    CPU_INIT\n"
    "    j      bsl_main\n"
    "bsl_trap_entry:\n"
    "    CPU_INIT\n"
    "    mov    %d4, %d8\n"
    "    mov    %d5, %d9\n"
    "    j      bsl_trap\n"

    /* Tabela de trap-uri: 8 clase x 32 bytes, aliniata la 256 */
    ".macro TRAP cls\n"
    "    .align 5\n"
    "    mov    %d8, \\cls\n"
    "    mov    %d9, %d15\n"             /* TIN */
    "    j      bsl_trap_entry\n"
    ".endm\n"
    ".align 8\n"
    ".globl __trap_table\n"
    "__trap_table:\n"
    "    TRAP 0\n TRAP 1\n TRAP 2\n TRAP 3\n"
    "    TRAP 4\n TRAP 5\n TRAP 6\n TRAP 7\n"
);

extern const uint32_t __trap_table[];

/* Raporteaza trap-ul (status 0xEE7<clasa>, data = TIN) si reia bucla */
void __attribute__((noreturn, used)) bsl_trap(uint32_t cls, uint32_t tin) {
    can1_send_response(0x0000EE70U | cls, tin);
    bsl_loop();
}

void __attribute__((noreturn, used)) bsl_main(void) {
    wdt_disable_all();

    cpu_endinit_clear();                         /* BTV este protejat ENDINIT */
    __asm__ volatile ("mtcr $btv, %0\n isync" :: "d" (__trap_table));
    cpu_endinit_set();

    can1_setup_bsl_objects();

    /* Trimite "BSL Ready" pe ID 0x101 (Status = 0x000000AA, Version = 0x00010009) */
    can1_send_response(0x000000AAU, 0x00010009U);

    bsl_loop();
}

static void __attribute__((noreturn)) bsl_loop(void) {
    uint32_t target_addr     = 0x70000000U;
    uint32_t flash_page_addr = 0xA0000000U;

    while (1) {
        /* 1. Prioritate maxima pe MO2 (ID 0x102 - Burst Data Stream) */
        if (CAN_MOCTR2 & (1U << 3)) {
            uint32_t d_low  = CAN_MODATAL2;
            uint32_t d_high = CAN_MODATAH2;
            CAN_MOCTR2      = (1U << 3); /* Clear NEWDAT */

            /* Nu suprascrie stiva/CSA; pointerul ramane -> PC vede mismatch */
            if (!is_reserved(target_addr, 8U)) {
                *(volatile uint32_t *)target_addr        = d_low;
                *(volatile uint32_t *)(target_addr + 4U) = d_high;
                target_addr += 8U;
            }
        }

        /* 2. Procesare comenzi pe MO0 (ID 0x100) */
        if (CAN_MOCTR0 & (1U << 3)) {
            uint32_t low  = CAN_MODATAL0;
            uint32_t high = CAN_MODATAH0;
            CAN_MOCTR0    = (1U << 3); /* Clear NEWDAT */

            uint8_t cmd   = (uint8_t)(low & 0xFFU);
            uint8_t arg1  = (uint8_t)((low >> 8) & 0xFFU);
            uint16_t arg2 = (uint16_t)((low >> 16) & 0xFFFFU);

            switch (cmd) {
                case 0x01U: {
                    uint32_t seg = high >> 24;     /* PFlash 0x80/0xA0, DFlash 0xAF */
                    if ((seg == 0x80U) || (seg == 0xA0U) || (seg == 0xAFU)) { flash_init_bsl(); }
                    uint32_t val = *(volatile uint32_t *)high;
                    can1_send_response(0x00000001U, val);
                    break;
                }

                case 0x02U: {
                    target_addr = high;
                    can1_send_response(0x00000002U, target_addr);
                    break;
                }

                case 0x03U: {
                    if (is_reserved(target_addr, 4U)) {
                        can1_send_response(0x0000EE03U, target_addr);
                        break;
                    }
                    if (arg1 & 0x01U) { cpu_endinit_clear(); }
                    if (arg1 & 0x02U) { safety_endinit_clear(); }

                    *(volatile uint32_t *)target_addr = high;
                    __asm__ volatile ("dsync");

                    if (arg1 & 0x02U) { safety_endinit_set(); }
                    if (arg1 & 0x01U) { cpu_endinit_set(); }

                    can1_send_response(0x00000003U, *(volatile uint32_t *)target_addr);
                    break;
                }

                case 0x04U: {
                    /* Verifica si sfarsitul intervalului DFlash, nu doar startul */
                    if ((high >= UCB_START_ADDR) ||
                        (((high >> 24) == 0xAFU) && (high + (uint32_t)arg1 * 0x2000U > UCB_START_ADDR))) {
                        can1_send_response(0x0000EE04U, 0xDEAD0001U);
                        break;
                    }
                    uint32_t err = flash_erase_sectors(high, (uint32_t)arg1);
                    can1_send_response((err == 0U) ? 0x00000004U : 0x0000EE04U, err);
                    break;
                }

                case 0x05U: {
                    if (((high >> 24) != 0xA0U) && ((high >> 24) != 0x80U)) {
                        flash_page_addr = 0xA0000000U;
                        can1_send_response(0x0000EE05U, 0xDEAD0002U);
                        break;
                    }
                    flash_page_addr = high;
                    uint32_t err = flash_enter_page_mode();
                    can1_send_response((err == 0U) ? 0x00000005U : 0x0000EE05U, err);
                    break;
                }

                case 0x06U: {
                    const uint32_t *src = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    for (uint32_t i = 0U; i < 32U; i++) {
                        flash_load_page_64bit(src[i * 2U], src[i * 2U + 1U]);
                    }
                    uint32_t err = flash_write_page(flash_page_addr);
                    can1_send_response((err == 0U) ? 0x00000006U : 0x0000EE06U, err);
                    break;
                }

                case 0x07U: {
                    if (high == 0x52535421U) {
                        can1_send_response(0x00000007U, 0x00000000U);
                        safety_endinit_clear();
                        SCU_SWRSTCON = (1U << 1);
                        safety_endinit_set();
                        while (1) {}
                    }
                    break;
                }

                case 0x08U: {
                    can1_send_response(0x00000008U, target_addr);
                    break;
                }

                case 0x09U: {
                    const uint32_t *pw = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    uint32_t err = flash_disable_protection((uint32_t)arg1, pw);
                    can1_send_response((err == 0U) ? 0x00000009U : 0x0000EE09U, err);
                    break;
                }

                case 0x0AU: {
                    flash_init_bsl();
                    if ((high < FLASH_CMD_BASE) || (high >= UCB_START_ADDR)) {
                        can1_send_response(0x0000EE0AU, 0xDEAD0001U);
                        break;
                    }
                    flash_page_addr = high;
                    uint32_t err = dflash_enter_page_mode();
                    can1_send_response((err == 0U) ? 0x0000000AU : 0x0000EE0AU, err);
                    break;
                }

                case 0x0BU: {
                    const uint32_t *src = (const uint32_t *)(0x70000000U + (uint32_t)arg2);
                    for (uint32_t i = 0U; i < 4U; i++) {
                        flash_load_page_64bit(src[i * 2U], src[i * 2U + 1U]);
                    }
                    uint32_t err = flash_write_page(flash_page_addr);
                    can1_send_response((err == 0U) ? 0x0000000BU : 0x0000EE0BU, err);
                    break;
                }
				
				case 0x0CU: { /* BULK READ: target_addr = start, HIGH = numar de word-uri */
					uint32_t len = high;
					uint32_t seg = target_addr >> 24;
				
					if ((target_addr < 0x80000000U) || ((target_addr & 0x3U) != 0U) ||
						(len == 0U) || (len > 0x4000U)) {            /* max 64 KB */
						can1_send_response(0x0000EE0CU, 0xDEAD0001U);
						break;
					}
					if ((seg == 0x80U) || (seg == 0xA0U) || (seg == 0xAFU)) {
						flash_init_bsl();                            /* MARP + MARD */
					}
					for (uint32_t i = 0U; i < len; i++) {
						if (CAN_MOCTR0 & (1U << 3)) { break; }  /* comanda noua pe 0x100: abandoneaza */
						uint32_t val = *(volatile uint32_t *)(target_addr + i * 4U);
						can1_send_response((i << 16) | 0x0CU, val);
						//wait a bit to recieve
						uint32_t t0 = *(volatile uint32_t *)0xF0000010U;              /* STM0_TIM0 */
						while ((*(volatile uint32_t *)0xF0000010U - t0) < (uint32_t)arg2 * 100U) {}
					}
					break;
				}

                default:
                    can1_send_response(0x0000FFFFU, low);
                    break;
            }
        }
    }
}
