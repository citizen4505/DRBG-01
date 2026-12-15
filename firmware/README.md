# Firmware DRBG-01

Program pro STM32F103C8T6 (Blue Pill) v jazyce C. Bez knihovny HAL: registry se nastavují přímo
podle referenčního manuálu RM0008, takže je v kódu vidět, co se v čipu děje.

Aktuální verze: **test periferií** (displej, reproduktor, tlačítka). Měření záření zatím ne.

## Soubory

| Soubor | Co dělá |
|---|---|
| `src/main.c` | testovací program: test displeje po zapnutí, testovací obrazovky |
| `src/displej.c/.h` | multiplex 4× 7 segmentů (TIM3, 10 kHz), znaky, čísla, jas |
| `src/repro.c/.h` | tóny a klapání na PB6 (TIM4_CH1, PWM), hlasitost HLA0–HLA5 |
| `src/tlacitka.c/.h` | MENU (PB5), SET (PA7), ošetření zákmitů 20 ms |
| `src/hodiny.c/.h` | takt 72 MHz z krystalu 8 MHz, SysTick 1 ms |
| `src/startup.c` | tabulka vektorů, příprava RAM před `main()` |
| `src/stm32f103.h` | adresy a bity registrů, které program používá |
| `stm32f103c8.ld` | rozložení paměti (flash 64 kB, RAM 20 kB) |
| `Makefile` | překlad a nahrání |

## Překlad a nahrání

```bash
sudo apt install gcc-arm-none-eabi stlink-tools   # jednou
cd firmware
make          # přeložit → build/drbg01.bin
make flash    # nahrát přes ST-Link V2
```

ST-Link → Blue Pill (4 vodiče na liště SWD na konci desky): **SWDIO, SWCLK, GND, 3,3 V**.
Při nahrávání nenapájej Blue Pill zároveň z jiného zdroje 3,3 V.
Pokud `st-flash` čip nenajde: drž RESET, spusť `make flash` a RESET pusť hned po spuštění.

## Použité piny

| Pin | Funkce |
|---|---|
| PB8–PB15 | segmenty A, B, C, D, E, F, G, DP (svítí při L) |
| PA3–PA6 | číslice DIG1–DIG4 přes BC327 (zapnuto při L) |
| PB6 | repro, TIM4_CH1 PWM → BC337 |
| PB5 | tlačítko MENU (na GND, interní pull-up) |
| PA7 | tlačítko SET (na GND, interní pull-up) |

## Postup testu

**Po zapnutí:**
1. Pípnutí 2 kHz → repro a budič žijí.
2. Test displeje (cca 15 s):
   - `8.8.8.8.` (všechno svítí),
   - segmenty **A, B, C, D, E, F, G, DP** postupně, na všech číslicích najednou.
     Když některý segment chybí všude, je chyba v jeho vodiči PB8–PB15 nebo v odporu 100 Ω.
     Když se rozsvítí jiný segment, než má, jsou prohozené vodiče segmentů,
   - číslice **DIG1 → DIG4** postupně (`8.` vždy na jedné pozici).
     Když je pořadí jiné nebo některá chybí, hledej chybu u PA3–PA6 nebo u Q1–Q4,
   - `0000` až `9999`, pak `donE`.
3. Na displeji zůstane `tESt`.

**Obrazovky** (MENU = další obrazovka s pípnutím 2 kHz, SET = akce):

| Displej | SET dělá | Co ověřit |
|---|---|---|
| `Cnt` → číslo | +1 a pípnutí 3 kHz | **Každý stisk musí přičíst přesně 1.** Když přičte víc, zákmity nejsou ošetřené (zvětšit `ZAKMIT_MS` v `tlacitka.c`). |
| `HLA0`–`HLA5` | další hlasitost + pípnutí | Hlasitost roste, HLA0 je ticho. Zapsat, které úrovně dávají smysl (návrh repro, bod 3 ověření). |
| `F1.0`–`F5.0` | další kmitočet (kHz) + tón 0,3 s | Najít kmitočet, kde repro hraje nejhlasitěji. |
| `JAS1`–`JAS3` | další jas | Jas se mění, nikde nesvítí „duchové“. Tady změřit odběr displeje. |
| `CLAP` → `CL--` | zapne/vypne klapání | Náhodné klapání ~4–5/s jako od GM trubice, displej počítá klapnutí. |
| `tESt` | znovu test displeje | |

Rozdílné tóny MENU (2 kHz) a SET (3 kHz) zároveň ukážou, které tlačítko program zaregistroval.

**Chybové hlášení:** `Err1` po zapnutí = krystal 8 MHz nenaběhl. Program pak běží na záložním
interním oscilátoru (64 MHz, méně přesném) a jinak funguje normálně.

Výchozí hodnoty po zapnutí: HLA3, JAS2, 2,5 kHz.
