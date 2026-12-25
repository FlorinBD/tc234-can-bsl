ENTRY(_start)

MEMORY
{
    /* CPU0 Local PSPR (Adresa oficiala de jump BootROM CAN-BSL pe AURIX TC2xx) */
    PSPR (rx!p) : ORIGIN = 0xC0000000, LENGTH = 8K
    /* CPU0 Local DSPR (112KB rezervati pentru compatibilitate TC234 120KB/184KB) */
    DSPR (w!xp) : ORIGIN = 0x70000000, LENGTH = 112K
}

SECTIONS
{
    .text :
    {
        KEEP(*(.text._start))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > PSPR

    .data :
    {
        *(.data*)
        . = ALIGN(4);
    } > DSPR AT > PSPR

    .bss (NOLOAD) :
    {
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
    } > DSPR

    /* Stiva: 0x70018000..0x7001A000, CSA: 0x7001A000..0x7001C000 (128 x 64B) */
    __stack_top = 0x7001A000;
    __csa_begin = 0x7001A000;
    __csa_end   = 0x7001C000;

    ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "startup-ul nu initializeaza .data/.bss")
}
