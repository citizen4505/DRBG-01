/*
 * displej.c – multiplex 7segmentového displeje přerušením z TIM3 (10 kHz)
 *
 * Princip (navrhy/DRBG-01 Display.md, kap. 4):
 *   - přerušení každých 100 µs, 10 tiků = 1 ms = slot jedné číslice,
 *   - 4 sloty = 4 ms = celý snímek → 250 Hz, oko blikání nevidí,
 *   - na začátku slotu: zhasnout vše → zapsat segmenty → zapnout novou číslici,
 *   - jas = po kolika tikách ze slotu číslici zhasneme.
 */
#include "displej.h"
#include "hodiny.h"
#include "stm32f103.h"

#define DIGITY_MASKA  (0xFu << 3)    /* PA3–PA6 */

/* Co má svítit na pozicích 0–3. Zapisuje hlavní program, čte přerušení → volatile. */
static volatile uint8_t buffer[4];

/* Kolik tiků z 10 číslice svítí: index 0 nepoužitý, JAS1 = 1, JAS2 = 4, JAS3 = 10 */
static const uint8_t JAS_TIKY[4] = { 0, 1, 4, 10 };
static volatile uint8_t jas_tiku = 4;

void displej_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    /* NEJDŘÍV nastavit výstupní hodnotu H (= nesvítí), AŽ PAK přepnout pin na výstup.
     * Jinak by na okamžik bliklo všechno najednou. */
    GPIOA->BSRR = DIGITY_MASKA;          /* číslice vypnuté */
    GPIOB->BSRR = 0xFFu << 8;            /* segmenty zhasnuté */

    /* PA3–PA6: v CRL má každý pin 4 bity, pin n začíná na bitu 4·n */
    uint32_t crl = GPIOA->CRL;
    for (int pin = 3; pin <= 6; pin++) {
        crl &= ~(0xFu << (pin * 4));                 /* vymazat 4 bity pinu */
        crl |=  (GPIO_VYSTUP_2MHZ << (pin * 4));     /* push-pull výstup */
    }
    GPIOA->CRL = crl;

    /* PB8–PB15: celý registr CRH, osmkrát kód 0x2 */
    GPIOB->CRH = 0x22222222u;

    /* TIM3: čítač tiká 1 MHz, přeteče po 100 tikách → 10 kHz */
    TIM3->PSC  = hodiny_tim_hz / 1000000u - 1u;
    TIM3->ARR  = 100u - 1u;
    TIM3->EGR  = TIM_EGR_UG;             /* hned načíst PSC */
    TIM3->SR   = 0;                      /* UG nastavil příznak, smazat ho */
    TIM3->DIER = TIM_DIER_UIE;           /* přerušení při přetečení */

    NVIC_IPR[IRQ_TIM3] = 0x80;           /* střední priorita (GM vstup bude mít vyšší) */
    NVIC_ISER0 = 1u << IRQ_TIM3;         /* povolit přerušení v NVIC */

    TIM3->CR1 = TIM_CR1_CEN;             /* spustit */
}

void displej_jas(uint8_t jas)
{
    if (jas < 1) jas = 1;
    if (jas > 3) jas = 3;
    jas_tiku = JAS_TIKY[jas];
}

void displej_vzory(uint8_t v0, uint8_t v1, uint8_t v2, uint8_t v3)
{
    buffer[0] = v0;
    buffer[1] = v1;
    buffer[2] = v2;
    buffer[3] = v3;
}

uint8_t displej_znak(char znak)
{
    /* switch = výběr podle hodnoty; každý „case“ vrátí vzor a funkce skončí */
    switch (znak) {
    case '0': return 0x3F;   /* A B C D E F   */
    case '1': return 0x06;   /*   B C         */
    case '2': return 0x5B;   /* A B   D E   G */
    case '3': return 0x4F;   /* A B C D     G */
    case '4': return 0x66;   /*   B C     F G */
    case '5': return 0x6D;   /* A   C D   F G */
    case '6': return 0x7D;   /* A   C D E F G */
    case '7': return 0x07;   /* A B C         */
    case '8': return 0x7F;   /* vše kromě tečky */
    case '9': return 0x6F;   /* A B C D   F G */
    case 'A': return 0x77;
    case 'b': return 0x7C;
    case 'C': return 0x39;
    case 'c': return 0x58;
    case 'd': return 0x5E;
    case 'E': return 0x79;
    case 'F': return 0x71;
    case 'H': return 0x76;
    case 'J': return 0x1E;
    case 'L': return 0x38;
    case 'n': return 0x54;
    case 'o': return 0x5C;
    case 'O': return 0x3F;
    case 'P': return 0x73;
    case 'r': return 0x50;
    case 'S': return 0x6D;
    case 't': return 0x78;
    case 'u': return 0x1C;
    case 'U': return 0x3E;
    case '-': return 0x40;
    case '_': return 0x08;
    default:  return 0x00;   /* mezera a neznámé znaky = nic nesvítí */
    }
}

void displej_text(const char *text)
{
    uint8_t v[4] = { 0, 0, 0, 0 };
    int pozice = 0;

    /* *text = aktuální znak; řetězec v C končí znakem 0 ('\0') */
    while (*text != '\0' && pozice <= 4) {
        if (*text == '.') {
            if (pozice > 0) v[pozice - 1] |= SEG_DP;   /* tečka k předchozímu znaku */
        } else if (pozice < 4) {
            v[pozice++] = displej_znak(*text);          /* pozice++ = použij, pak zvyš */
        } else {
            break;
        }
        text++;
    }
    displej_vzory(v[0], v[1], v[2], v[3]);
}

void displej_cislo(uint16_t cislo)
{
    uint8_t v[4] = { 0, 0, 0, 0 };
    if (cislo > 9999) cislo = 9999;

    /* Od nejnižšího řádu: % 10 = zbytek po dělení (poslední číslice), / 10 = odříznout ji */
    for (int pozice = 3; pozice >= 0; pozice--) {
        v[pozice] = displej_znak((char) ('0' + cislo % 10));
        cislo /= 10;
        if (cislo == 0) break;     /* zbylé pozice vlevo zůstanou prázdné */
    }
    displej_vzory(v[0], v[1], v[2], v[3]);
}

/* Obsluha přerušení TIM3 – jméno musí přesně sedět s tabulkou vektorů ve startup.c */
void TIM3_IRQHandler(void)
{
    static uint8_t tik;        /* static uvnitř funkce = hodnota přežije mezi voláními */
    static uint8_t cislice;

    TIM3->SR = ~TIM_SR_UIF;    /* smazat příznak (zápisem 0), jinak by přerušení běželo pořád */

    if (tik == 0) {
        uint8_t vzor = buffer[cislice];
        GPIOA->BSRR = DIGITY_MASKA;                     /* 1. vypnout všechny číslice */
        /* 2. segmenty jedním zápisem: svítí = L (horní půlka BSRR), zhasnuto = H (dolní) */
        GPIOB->BSRR = ((uint32_t) (uint8_t) ~vzor << 8)      /* tyto piny do H */
                    | ((uint32_t) vzor << (8 + 16));         /* tyto piny do L */
        GPIOA->BRR = 1u << (3 + cislice);               /* 3. zapnout číslici (L) */
    }
    if (tik == jas_tiku) {
        GPIOA->BSRR = DIGITY_MASKA;    /* jas: zbytek slotu tma (u JAS3 = 10 nenastane) */
    }

    if (++tik >= 10) {
        tik = 0;
        cislice = (cislice + 1u) & 3u;  /* & 3 = zbytek po dělení 4 → 0,1,2,3,0,… */
    }
}
