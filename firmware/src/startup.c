/*
 * startup.c – co se stane po zapnutí, ještě před main()
 *
 * Po resetu procesor Cortex-M3 přečte z adresy 0x08000000 tabulku vektorů:
 *   položka 0 = počáteční hodnota ukazatele zásobníku (stack pointer),
 *   položka 1 = adresa funkce Reset_Handler (tam program začne),
 *   další položky = adresy obsluh přerušení.
 * Reset_Handler připraví paměť RAM a zavolá main().
 */
#include <stdint.h>

/*
 * Symboly, které vytvoří linker podle souboru stm32f103c8.ld.
 * „extern“ = proměnná existuje jinde, tady ji jen ohlašujeme.
 * Zajímá nás jen ADRESA symbolu (&_sdata), ne jeho hodnota.
 */
extern uint32_t _sidata;  /* kde ve flash leží počáteční hodnoty proměnných */
extern uint32_t _sdata;   /* začátek inicializovaných proměnných v RAM */
extern uint32_t _edata;   /* konec */
extern uint32_t _sbss;    /* začátek nulovaných proměnných v RAM */
extern uint32_t _ebss;    /* konec */
extern uint32_t _estack;  /* vrchol zásobníku = konec RAM */

int main(void);

void Reset_Handler(void)
{
    /* 1. Proměnné s počáteční hodnotou (např. int x = 5;) zkopírovat z flash do RAM */
    uint32_t *zdroj = &_sidata;          /* uint32_t * = ukazatel na 32bitové číslo */
    uint32_t *cil   = &_sdata;
    while (cil < &_edata) {
        *cil++ = *zdroj++;               /* *cil = hodnota na adrese; ++ posune ukazatel o 4 bajty */
    }

    /* 2. Proměnné bez počáteční hodnoty vynulovat (C to zaručuje) */
    for (cil = &_sbss; cil < &_ebss; cil++) {
        *cil = 0;
    }

    /* 3. Spustit hlavní program */
    main();

    /* main() by nikdy neměla skončit; kdyby ano, zůstaneme tady */
    for (;;) { }
}

/* Obsluha pro přerušení, která nepoužíváme: nekonečná smyčka (snadno ji najde debugger) */
void Default_Handler(void)
{
    for (;;) { }
}

/*
 * __attribute__((weak, alias("Default_Handler"))):
 *   „weak“  = slabá definice; když jinde v programu napíšu funkci
 *             se stejným jménem (např. TIM3_IRQHandler v displej.c),
 *             použije se ta moje,
 *   „alias“ = jinak je to jen jiné jméno pro Default_Handler.
 */
#define SLABY __attribute__((weak, alias("Default_Handler")))

void NMI_Handler(void)        SLABY;
void HardFault_Handler(void)  SLABY;
void MemManage_Handler(void)  SLABY;
void BusFault_Handler(void)   SLABY;
void UsageFault_Handler(void) SLABY;
void SVC_Handler(void)        SLABY;
void DebugMon_Handler(void)   SLABY;
void PendSV_Handler(void)     SLABY;
void SysTick_Handler(void)    SLABY;
void TIM3_IRQHandler(void)    SLABY;
void TIM4_IRQHandler(void)    SLABY;

/*
 * Tabulka vektorů. __attribute__((section(".isr_vector"))) řekne linkeru,
 * ať ji dá úplně na začátek flash. „used“ = nevyhazovat, i když ji
 * nikdo v C nevolá.
 *
 * Typ položky: ukazatel na funkci bez parametrů – void (*)(void).
 * Počet: 16 položek jádra + 43 přerušení STM32F103 (medium density).
 */
typedef void (*vektor_t)(void);

__attribute__((section(".isr_vector"), used))
const vektor_t tabulka_vektoru[16 + 43] = {
    (vektor_t) &_estack,      /*  0 počáteční stack pointer */
    Reset_Handler,            /*  1 */
    NMI_Handler,              /*  2 */
    HardFault_Handler,        /*  3 */
    MemManage_Handler,        /*  4 */
    BusFault_Handler,         /*  5 */
    UsageFault_Handler,       /*  6 */
    0, 0, 0, 0,               /*  7–10 rezervováno */
    SVC_Handler,              /* 11 */
    DebugMon_Handler,         /* 12 */
    0,                        /* 13 rezervováno */
    PendSV_Handler,           /* 14 */
    SysTick_Handler,          /* 15 */

    /* Přerušení periferií: index = 16 + číslo přerušení.
     * [x] = … je „určený inicializátor“: zapíše jen položku x,
     * ostatní zůstanou 0 (nepoužívané přerušení nikdy nepovolíme). */
    [16 + 29] = TIM3_IRQHandler,
    [16 + 30] = TIM4_IRQHandler,
};
