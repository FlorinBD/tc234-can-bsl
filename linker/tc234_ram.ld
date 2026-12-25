ENTRY(_start)

MEMORY
{
    /* CPU0 Local PSPR (BootROM TC2xx loads & jumps to 0xC0000000) */
    PSPR (rx!p) : ORIGIN = 0xC0000000, LENGTH = 24K
    /* CPU0 Local DSPR */
    DSPR (w!xp) : ORIGIN = 0x70000000, LENGTH = 184K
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

    _estack = ORIGIN(DSPR) + LENGTH(DSPR) - 16;
}
