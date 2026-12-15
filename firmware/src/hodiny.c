/*
 * hodiny.c – takt procesoru 72 MHz a počítadlo milisekund
 *
 * Po resetu běží STM32 z vnitřního RC oscilátoru HSI 8 MHz.
 * Blue Pill má krystal 8 MHz (HSE). Postup (RM0008 kap. 7):
 *   HSE 8 MHz → PLL ×9 → 72 MHz = takt jádra (SYSCLK)
 *   sběrnice APB1 smí mít max. 36 MHz → dělička /2
 *   časovače na APB1 dostávají při děličce ≠ 1 dvojnásobek → 72 MHz
 */
#include "hodiny.h"
#include "stm32f103.h"

uint32_t hodiny_tim_hz;               /* globální proměnná, viz hodiny.h */

static volatile uint32_t pocet_ms;    /* static = viditelná jen v tomto souboru */

int hodiny_init(void)
{
    int krystal_ok = 1;
    uint32_t takt_hz;

    /* 1. Zapnout krystal HSE a počkat, až se rozkmitá (s časovým limitem) */
    RCC->CR |= RCC_CR_HSEON;          /* |= nastaví bit, ostatní nechá být */
    uint32_t limit = 500000;
    while (!(RCC->CR & RCC_CR_HSERDY)) {   /* & vybere jeden bit; ! = „není“ */
        if (--limit == 0) {           /* --limit: nejdřív odečti 1, pak porovnej */
            krystal_ok = 0;
            break;                    /* vyskočit ze smyčky */
        }
    }

    /* 2. Flash nestíhá 72 MHz: 2 čekací cykly + předčítání (RM0008 kap. 3.3.3) */
    FLASH->ACR = (1u << 4) | 2u;      /* PRFTBE = 1, LATENCY = 2 */

    /* 3. Nastavit PLL a děličky (PLL musí být při nastavování vypnutý, po resetu je) */
    uint32_t cfgr = RCC->CFGR;
    cfgr &= ~((0xFu << 18) | (1u << 16) | (7u << 8));   /* ~ = negace: vymazat bity */
    if (krystal_ok) {
        cfgr |= (1u << 16);           /* PLLSRC = HSE */
        cfgr |= (7u << 18);           /* PLLMUL = ×9  (kód 0111) → 8 × 9 = 72 MHz */
        takt_hz = 72000000u;
    } else {
        /* Záloha: HSI/2 = 4 MHz × 16 = 64 MHz (kód 1110). Méně přesné, ale funguje. */
        cfgr |= (14u << 18);
        takt_hz = 64000000u;
    }
    cfgr |= (4u << 8);                /* PPRE1 = /2 (kód 100) → APB1 max. 36 MHz */
    RCC->CFGR = cfgr;

    /* 4. Zapnout PLL a počkat na zámek */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) { }

    /* 5. Přepnout takt jádra na PLL (SW = 10) a počkat na potvrzení (SWS = 10) */
    RCC->CFGR = (RCC->CFGR & ~3u) | 2u;
    while (((RCC->CFGR >> 2) & 3u) != 2u) { }

    /* APB1 dělí /2 → časovače na APB1 běží na plném taktu */
    hodiny_tim_hz = takt_hz;

    /* 6. SysTick: přerušení každou 1 ms. LOAD = počet taktů za 1 ms − 1 */
    SYSTICK->LOAD = takt_hz / 1000u - 1u;
    SYSTICK->VAL  = 0;
    SCB_SHPR3 = (SCB_SHPR3 & 0x00FFFFFFu) | (0xC0u << 24);   /* priorita 0xC0 (nízká) */
    SYSTICK->CTRL = 7u;               /* zapnout + přerušení + hodiny = takt jádra */

    return krystal_ok;
}

void hodiny_tik(void)
{
    pocet_ms++;
}

uint32_t hodiny_ms(void)
{
    return pocet_ms;   /* čtení 32 bitů je na Cortex-M3 jedna instrukce → bezpečné */
}
