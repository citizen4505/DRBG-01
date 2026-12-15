/*
 * hodiny.h – nastavení taktu procesoru a počítadlo milisekund
 */
#ifndef HODINY_H
#define HODINY_H

#include <stdint.h>

/* Kmitočet, na kterém tikají časovače TIM2–TIM4 (Hz). Nastaví hodiny_init(). */
extern uint32_t hodiny_tim_hz;

/* Nastaví takt 72 MHz z krystalu 8 MHz a spustí SysTick s přerušením každou 1 ms.
 * Vrací 1 = krystal běží, 0 = krystal nenaběhl a jede se z interního RC (64 MHz). */
int hodiny_init(void);

/* Počet milisekund od zapnutí (přeteče po 49 dnech, rozdíly časů to nevadí) */
uint32_t hodiny_ms(void);

/* Volá SysTick_Handler každou 1 ms – zvýší počítadlo */
void hodiny_tik(void);

#endif
