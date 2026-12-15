/*
 * stm32f103c8.ld – skript linkeru: kam do paměti čipu co patří
 *
 * STM32F103C8T6: flash 64 kB od 0x08000000, RAM 20 kB od 0x20000000.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}

/* Zásobník roste od konce RAM směrem dolů */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Tabulka vektorů musí být na úplném začátku flash */
    .isr_vector :
    {
        KEEP(*(.isr_vector))
    } > FLASH

    /* Kód programu a konstanty */
    .text :
    {
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Tabulky pro výjimky C++/ladění (u nás prázdné, linker je ale může chtít) */
    .ARM.exidx :
    {
        *(.ARM.exidx*)
    } > FLASH

    /* Proměnné s počáteční hodnotou: místo v RAM, hodnoty uložené ve flash */
    _sidata = LOADADDR(.data);
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* Proměnné bez počáteční hodnoty – startup.c je vynuluje */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* Kontrola: na zásobník musí zbýt aspoň 2 kB */
    ._kontrola_zasobniku (NOLOAD) :
    {
        . = ALIGN(8);
        . = . + 2K;
    } > RAM
}
