/*
 * tlacitka.h – tlačítka MENU (PB5) a SET (PA7), spínají na GND, interní pull-up
 */
#ifndef TLACITKA_H
#define TLACITKA_H

#include <stdint.h>

/* enum = pojmenované celé konstanty: TL_MENU = 0, TL_SET = 1, TL_POCET = 2 */
typedef enum {
    TL_MENU = 0,
    TL_SET,
    TL_POCET
} tlacitko_t;

void tlacitka_init(void);

/* Vrátí 1, pokud bylo tlačítko od posledního dotazu stisknuto (a stisk „spotřebuje“), jinak 0 */
int tlacitka_stisk(tlacitko_t tl);

/* Vrátí 1, pokud je tlačítko právě teď drženo (po ošetření zákmitů) */
int tlacitka_drzeno(tlacitko_t tl);

/* Volá SysTick každou 1 ms – čte piny a ošetřuje zákmity */
void tlacitka_tik(void);

#endif
