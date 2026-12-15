/*
 * repro.c – tóny na PB6 hardwarovým PWM časovače TIM4
 *
 * Režim PWM 1: výstup je H, dokud čítač CNT < CCR1, pak L do konce periody.
 *   perioda (ARR + 1) tiků po 1 µs → kmitočet tónu
 *   CCR1 = kolik µs z periody je H → střída = hlasitost
 *   CCR1 = 0 → výstup je trvale L = ticho a repro bez proudu
 */
#include "repro.h"
#include "hodiny.h"
#include "stm32f103.h"

/* Střída v promile (‰) pro HLA0–HLA5. Orientační – doladit poslechem a zapsat do návrhu. */
static const uint16_t STRIDA_PROMILE[6] = { 0, 20, 50, 100, 250, 500 };

static uint8_t hlasitost = 3;                /* výchozí HLA3 (návrh tlačítek) */
static volatile uint16_t zbyva_ms;           /* kolik ms ještě hraje aktuální tón */

void repro_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    /* Časovač nastavit a spustit dřív, než pin přepneme na časovač.
     * Do té doby je PB6 vstup a R2 10k drží BC337 zavřený. */
    TIM4->PSC   = hodiny_tim_hz / 1000000u - 1u;   /* 1 tik = 1 µs */
    TIM4->ARR   = 1000u - 1u;                      /* zatím 1 kHz, na tom nesejde */
    TIM4->CCR1  = 0;                               /* ticho */
    TIM4->CCMR1 = (6u << 4) | (1u << 3);           /* OC1M = 110 (PWM 1), OC1PE = předvolba */
    TIM4->CCER  = 1u << 0;                         /* CC1E: výstup kanálu 1 zapnutý, aktivní H */
    TIM4->CR1   = TIM_CR1_ARPE;                    /* změna ARR až na konci periody (bez lupnutí) */
    TIM4->EGR   = TIM_EGR_UG;                      /* načíst PSC, ARR, CCR1 hned */
    TIM4->CR1  |= TIM_CR1_CEN;

    /* PB6 = alternativní funkce (výstup TIM4_CH1), CRL bity 24–27 */
    GPIOB->CRL = (GPIOB->CRL & ~(0xFu << 24)) | (GPIO_ALT_VYSTUP_2MHZ << 24);
}

void repro_hlasitost(uint8_t hla)
{
    if (hla > 5) hla = 5;
    hlasitost = hla;
}

uint8_t repro_dej_hlasitost(void)
{
    return hlasitost;
}

void repro_ton(uint16_t kmitocet_hz, uint16_t delka_ms)
{
    if (kmitocet_hz < 100 || delka_ms == 0) return;

    uint32_t perioda = 1000000u / kmitocet_hz;              /* v µs */
    uint32_t sepnuto = perioda * STRIDA_PROMILE[hlasitost] / 1000u;

    /* Tři zápisy musí proběhnout „naráz“, aby mezi ně nevlezl SysTick a
     * neztlumil tón v půlce nastavování → na chvilku zakázat přerušení. */
    preruseni_zakaz();
    TIM4->ARR  = perioda - 1u;
    TIM4->CCR1 = sepnuto;           /* při HLA0 je 0 → ticho */
    zbyva_ms   = delka_ms;
    preruseni_povol();
}

void repro_klap(void)
{
    /* Orientačně 1–5 ms (návrh repro). 3 kHz × 2 ms = 6 kmitů – zní jako „tik“. */
    repro_ton(3000, 2);
}

void repro_tik(void)
{
    if (zbyva_ms > 0) {
        zbyva_ms--;
        if (zbyva_ms == 0) {
            TIM4->CCR1 = 0;          /* konec tónu: PB6 zůstane v L */
        }
    }
}
