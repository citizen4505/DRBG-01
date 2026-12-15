/*
 * displej.h – 4místný 7segmentový displej FYQ-5641BUHR-21 (společná anoda), multiplex
 *
 * Zapojení (navrhy/DRBG-01 Display.md):
 *   segmenty A, B, C, D, E, F, G, DP = PB8 … PB15, svítí při L
 *   číslice DIG1 … DIG4             = PA3 … PA6,   zapnutá při L (PNP BC327)
 */
#ifndef DISPLEJ_H
#define DISPLEJ_H

#include <stdint.h>

/* Bity vzoru segmentů: 1 = segment svítí. Bit 0 = A … bit 6 = G, bit 7 = tečka. */
#define SEG_A   (1u << 0)
#define SEG_B   (1u << 1)
#define SEG_C   (1u << 2)
#define SEG_D   (1u << 3)
#define SEG_E   (1u << 4)
#define SEG_F   (1u << 5)
#define SEG_G   (1u << 6)
#define SEG_DP  (1u << 7)

void displej_init(void);

/* Jas 1–3 (JAS1 = 1/10, JAS2 = 4/10, JAS3 = 10/10 slotu, viz návrh displeje) */
void displej_jas(uint8_t jas);

/* Zapíše 4 vzory segmentů přímo (pozice 0 = DIG1 vlevo) */
void displej_vzory(uint8_t v0, uint8_t v1, uint8_t v2, uint8_t v3);

/* Zapíše text (max. 4 znaky). Tečka se přidá k předchozímu znaku: "F2.5" = 3 pozice.
 * Text kratší než 4 pozice se doplní mezerami zprava. */
void displej_text(const char *text);

/* Zapíše číslo 0–9999 zarovnané doprava, bez úvodních nul */
void displej_cislo(uint16_t cislo);

/* Vzor segmentů pro jeden znak (číslice, písmena, '-', '_', ' ') */
uint8_t displej_znak(char znak);

#endif
