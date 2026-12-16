/*
 * repro.h – reproduktor 100 Ω přes BC337 na PB6 (TIM4_CH1, PWM)
 *
 * Kmitočet PWM = výška tónu (pevně REPRO_KMITOCET_HZ),
 * střída PWM = hlasitost (navrhy/DRBG-01 Reproduktor.md).
 * Mimo tón je PB6 vždy v L (repro bez proudu).
 */
#ifndef REPRO_H
#define REPRO_H

#include <stdint.h>

/* Pevný kmitočet všech tónů (vybráno poslechem 16. 12. 2026) */
#define REPRO_KMITOCET_HZ  1000u

/* Nejvyšší stupeň hlasitosti: HLA0 = ticho, HLA1–HLA3 */
#define REPRO_HLA_MAX  3u

void repro_init(void);

/* Hlasitost 0–3 (HLA0 = ticho, HLA1 = 2 %, HLA2 = 5 %, HLA3 = 10 % střídy) */
void repro_hlasitost(uint8_t hla);
uint8_t repro_dej_hlasitost(void);

/* Zahraje tón REPRO_KMITOCET_HZ po dobu (ms) aktuální hlasitostí. Nečeká – vrátí se hned. */
void repro_ton(uint16_t delka_ms);

/* Krátké klapnutí jako od GM trubice */
void repro_klap(void);

/* Volá SysTick každou 1 ms – hlídá konec tónu */
void repro_tik(void);

#endif
