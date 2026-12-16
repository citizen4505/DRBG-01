/*
 * main.c – DRBG-01, testovací firmware periferií (displej, reproduktor, tlačítka)
 *
 * Po zapnutí:
 *   1. pípnutí (repro žije),
 *   2. automatický test displeje (všechny segmenty, každý segment zvlášť,
 *      každá číslice zvlášť, číslice 0–9, „donE“),
 *   3. testovací obrazovky. MENU = další obrazovka, SET = akce na obrazovce.
 *
 * Obrazovky (pořadí při mačkání MENU):
 *   Cnt   počítadlo stisků SET – každý stisk musí přičíst PRÁVĚ 1
 *   HLAx  hlasitost 0–3, SET = další úroveň (bez pípnutí)
 *   JASx  jas displeje 1–3, SET = další jas
 *   CLAP  simulace klapání GM trubice, SET = zapnout/vypnout, displej počítá klapnutí
 *   tESt  SET = znovu spustit test displeje
 *
 * Tlačítka nepípají. Všechny tóny mají pevný kmitočet REPRO_KMITOCET_HZ (repro.h).
 *
 * Časování: SysTick každou 1 ms (tlačítka, délka tónů, čas),
 *           TIM3 každých 100 µs (multiplex displeje), TIM4 = PWM pro repro.
 */
#include <stdint.h>
#include "stm32f103.h"
#include "hodiny.h"
#include "displej.h"
#include "repro.h"
#include "tlacitka.h"

typedef enum {
    OBR_POCITADLO = 0,
    OBR_HLASITOST,
    OBR_JAS,
    OBR_KLAP,
    OBR_TEST,
    OBR_POCET            /* počet obrazovek – vždy poslední */
} obrazovka_t;

/* ------------------------------------------------------------------ */
/* SysTick – každou 1 ms                                               */
/* ------------------------------------------------------------------ */
void SysTick_Handler(void)
{
    hodiny_tik();
    tlacitka_tik();
    repro_tik();
}

/* ------------------------------------------------------------------ */
/* Pomocné funkce                                                      */
/* ------------------------------------------------------------------ */

/* Je čas „cil“ už za námi? Rozdíl přes int32_t funguje i při přetečení počítadla. */
static int uplynulo(uint32_t cil)
{
    return (int32_t) (hodiny_ms() - cil) >= 0;
}

/* Jednoduchý generátor pseudonáhodných čísel (lineární kongruenční) */
static uint32_t nahoda(void)
{
    static uint32_t stav = 12345u;
    stav = stav * 1103515245u + 12345u;
    return stav >> 16;
}

/*
 * Jeden krok testu displeje. Nastaví displej a vrátí, kolik ms má krok
 * trvat. Vrátí 0, když je test u konce.
 */
static uint16_t test_displeje_krok(int krok)
{
    if (krok == 0) {                                 /* vše svítí: „8.8.8.8.“ */
        displej_vzory(0xFF, 0xFF, 0xFF, 0xFF);
        return 1500;
    }
    krok -= 1;
    if (krok < 8) {                                  /* segmenty A, B, … G, DP postupně */
        uint8_t s = (uint8_t) (1u << krok);          /* na všech číslicích stejný */
        displej_vzory(s, s, s, s);
        return 600;
    }
    krok -= 8;
    if (krok < 4) {                                  /* číslice DIG1 … DIG4 postupně */
        uint8_t v[4] = { 0, 0, 0, 0 };
        v[krok] = 0xFF;
        displej_vzory(v[0], v[1], v[2], v[3]);
        return 600;
    }
    krok -= 4;
    if (krok < 10) {                                 /* „0000“, „1111“, … „9999“ */
        uint8_t z = displej_znak((char) ('0' + krok));
        displej_vzory(z, z, z, z);
        return 400;
    }
    krok -= 10;
    if (krok == 0) {
        displej_text("donE");
        return 1000;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Hlavní program                                                      */
/* ------------------------------------------------------------------ */
int main(void)
{
    int krystal_ok = hodiny_init();
    displej_init();
    repro_init();
    tlacitka_init();

    displej_jas(2);                  /* výchozí JAS2 */
    repro_hlasitost(3);              /* výchozí HLA3 */

    /* Stav testovacího programu */
    obrazovka_t obrazovka = OBR_TEST;
    int test_bezi = 1;               /* po zapnutí rovnou test displeje */
    int test_krok = 0;
    uint32_t dalsi_krok = hodiny_ms();

    uint16_t pocitadlo = 0;
    uint8_t  jas = 2;
    int      klap_zapnuto = 0;
    uint16_t klap_pocet = 0;
    uint32_t dalsi_klap = 0;
    uint32_t popisek_do = 0;         /* do kdy se ukazuje popisek obrazovky */

    if (!krystal_ok) {
        /* Krystal 8 MHz nenaběhl – běží záložní takt. Ukázat chybu 2 s. */
        displej_text("Err1");
        dalsi_krok = hodiny_ms() + 2000u;
        while (!uplynulo(dalsi_krok)) { }
    }

    repro_ton(150);                  /* úvodní pípnutí */

    for (;;) {                       /* nekonečná hlavní smyčka */
        int menu = tlacitka_stisk(TL_MENU);
        int set  = tlacitka_stisk(TL_SET);

        /* ---- MENU: přechod na další obrazovku ---- */
        if (menu) {
            test_bezi = 0;
            klap_zapnuto = 0;
            obrazovka = (obrazovka_t) ((obrazovka + 1) % OBR_POCET);

            /* U obrazovek, kde je jen číslo, nejdřív 1 s popisek */
            popisek_do = hodiny_ms();
            if (obrazovka == OBR_POCITADLO) {
                displej_text("Cnt");
                popisek_do += 1000u;
            } else if (obrazovka == OBR_KLAP) {
                displej_text("CLAP");
                popisek_do += 1000u;
            }
            set = 0;                 /* stisk SET ve stejné chvíli ignorovat */
        }

        /* ---- Běžící test displeje má přednost ---- */
        if (test_bezi) {
            if (uplynulo(dalsi_krok)) {
                uint16_t trvani = test_displeje_krok(test_krok++);
                if (trvani == 0) {
                    test_bezi = 0;   /* konec testu → obrazovka tESt */
                } else {
                    dalsi_krok = hodiny_ms() + trvani;
                }
            }
            continue;                /* continue = přeskočit zbytek smyčky, jít znovu od začátku */
        }

        /* ---- Akce tlačítka SET podle obrazovky ---- */
        if (set) {
            switch (obrazovka) {
            case OBR_POCITADLO:
                pocitadlo = (pocitadlo >= 9999u) ? 0 : pocitadlo + 1u;  /* podmínka ? ano : ne */
                break;               /* break = konec tohoto „case“ */

            case OBR_HLASITOST:
                repro_hlasitost((uint8_t) ((repro_dej_hlasitost() + 1u) % (REPRO_HLA_MAX + 1u)));  /* 0→1→2→3→0 */
                break;

            case OBR_JAS:
                jas = (uint8_t) (jas % 3u + 1u);   /* 1 → 2 → 3 → 1 */
                displej_jas(jas);
                break;

            case OBR_KLAP:
                klap_zapnuto = !klap_zapnuto;      /* ! převrátí 0 ↔ 1 */
                klap_pocet = 0;
                dalsi_klap = hodiny_ms();
                popisek_do = hodiny_ms();          /* zrušit popisek */
                break;

            case OBR_TEST:
                test_bezi = 1;
                test_krok = 0;
                dalsi_krok = hodiny_ms();
                continue;

            default:
                break;
            }
        }

        /* ---- Simulace klapání: náhodné odstupy 20–420 ms (průměr ~4,5 klapnutí/s) ---- */
        if (obrazovka == OBR_KLAP && klap_zapnuto && uplynulo(dalsi_klap)) {
            repro_klap();
            if (klap_pocet < 9999u) klap_pocet++;
            dalsi_klap = hodiny_ms() + 20u + nahoda() % 400u;
        }

        /* ---- Překreslit displej (ne během popisku) ---- */
        if (!uplynulo(popisek_do)) continue;

        switch (obrazovka) {
        case OBR_POCITADLO:
            displej_cislo(pocitadlo);
            break;

        case OBR_HLASITOST: {
            /* složené závorky = vlastní blok, aby šlo uvnitř „case“ deklarovat proměnnou */
            char t[5] = { 'H', 'L', 'A', (char) ('0' + repro_dej_hlasitost()), '\0' };
            displej_text(t);
            break;
        }

        case OBR_JAS: {
            char t[5] = { 'J', 'A', 'S', (char) ('0' + jas), '\0' };
            displej_text(t);
            break;
        }

        case OBR_KLAP:
            if (klap_zapnuto) displej_cislo(klap_pocet);
            else              displej_text("CL--");
            break;

        case OBR_TEST:
            displej_text("tESt");
            break;

        default:
            break;
        }
    }
}
