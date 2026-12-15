/*
 * tlacitka.c – čtení tlačítek s ošetřením zákmitů
 *
 * Mechanický kontakt při stisku i puštění několik ms „zakmitává“ (rychle
 * spíná a rozpíná). Kdybychom četli pin přímo, jeden stisk by se mohl
 * započítat třikrát. Řešení: nový stav přijmeme, až když vydrží beze změny
 * ZAKMIT_MS milisekund v kuse.
 */
#include "tlacitka.h"
#include "stm32f103.h"

#define ZAKMIT_MS  20u     /* návrh tlačítek: orientačně 20–50 ms */

static uint8_t stabilni[TL_POCET];             /* 1 = drženo (po ošetření) */
static uint8_t citac[TL_POCET];                /* jak dlouho trvá odlišný stav */
static volatile uint8_t udalost[TL_POCET];     /* 1 = čeká nepřečtený stisk */

void tlacitka_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    /* Vstup s pull-up: kód 0x8 v CRL + bit v ODR = 1 (0 by znamenalo pull-down) */
    GPIOB->CRL = (GPIOB->CRL & ~(0xFu << 20)) | (GPIO_VSTUP_PULL << 20);   /* PB5 */
    GPIOB->BSRR = 1u << 5;
    GPIOA->CRL = (GPIOA->CRL & ~(0xFu << 28)) | (GPIO_VSTUP_PULL << 28);   /* PA7 */
    GPIOA->BSRR = 1u << 7;
}

/* Surový stav pinu: stisk = L, proto negace */
static uint8_t precti_pin(tlacitko_t tl)
{
    if (tl == TL_MENU) return (GPIOB->IDR & (1u << 5)) == 0;
    else               return (GPIOA->IDR & (1u << 7)) == 0;
}

void tlacitka_tik(void)
{
    for (int i = 0; i < TL_POCET; i++) {
        uint8_t ted = precti_pin((tlacitko_t) i);

        if (ted == stabilni[i]) {
            citac[i] = 0;                    /* nic nového, nebo jen zákmit – znovu od nuly */
        } else if (++citac[i] >= ZAKMIT_MS) {
            stabilni[i] = ted;               /* nový stav vydržel → přijmout */
            citac[i] = 0;
            if (ted) udalost[i] = 1;         /* hrana uvolněno → stisknuto */
        }
    }
}

int tlacitka_stisk(tlacitko_t tl)
{
    int bylo;
    /* Přečíst a smazat musí proběhnout bez přerušení, jinak by se mohl ztratit stisk */
    preruseni_zakaz();
    bylo = udalost[tl];
    udalost[tl] = 0;
    preruseni_povol();
    return bylo;
}

int tlacitka_drzeno(tlacitko_t tl)
{
    return stabilni[tl];
}
