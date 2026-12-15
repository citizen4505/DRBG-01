/*
 * repro.h – reproduktor 100 Ω přes BC337 na PB6 (TIM4_CH1, PWM)
 *
 * Kmitočet PWM = výška tónu, střída PWM = hlasitost (navrhy/DRBG-01 Reproduktor.md).
 * Mimo tón je PB6 vždy v L (repro bez proudu).
 */
#ifndef REPRO_H
#define REPRO_H

#include <stdint.h>

void repro_init(void);

/* Hlasitost 0–5 (HLA0 = ticho … HLA5 = střída 50 %) */
void repro_hlasitost(uint8_t hla);
uint8_t repro_dej_hlasitost(void);

/* Zahraje tón (Hz) po dobu (ms) aktuální hlasitostí. Nečeká – vrátí se hned. */
void repro_ton(uint16_t kmitocet_hz, uint16_t delka_ms);

/* Krátké klapnutí jako od GM trubice */
void repro_klap(void);

/* Volá SysTick každou 1 ms – hlídá konec tónu */
void repro_tik(void);

#endif
