# Tlačítka 2x 

## Zapojení
```
Tl.1 MENU: PB5 ── tlačítko ── GND   (interní pull-up)
Tl.2 SET:  PA7 ── tlačítko ── GND   (interní pull-up)
```

## Přiřazení pinů
- **Tl.2 SET na PA7** (PB6 = repro, viz `DRBG-01 Reproduktor.md`; PB7 = ~CHRG nabíječe, viz `DRBG-01 Napajeni.md`).
- **Tl.1 MENU na PB5**. Původně PB0, ale použitá deska Blue Pill ho nemá vyvedený (změna 14. 12. 2026). PB5 je obyčejný GPIO bez vazby na JTAG (na rozdíl od PB3/PB4/PA15).

## Uživatelské rozhraní – 2 tlačítka + menu
### Provozní režim
| Akce | Výsledek |
|---|---|
| Tl.2 SET | jednotka **Sv.h** (µSv/h) → **dAv.** (dávka µSv) → **CPM**; popisek 1 s; pípnutí |
| Tl.1 MENU | vstup do menu |
| Saturace | blikající **-OL-**, plný jas, přebije vše (i menu); tlačítka nereagují; zvukový poplach |
| Tečka 4. číslice | svítí = slabá baterie (< 3,4 V), bliká = nabíjení (adaptér na banánkách, signál ~CHRG na PB7) |
| Hodnota > 9999 | **-HI-** |

### Menu (Tl.1 = další položka, Tl.2 = změna hodnoty, ihned se projeví)
| Položka | Displej | Hodnoty (Tl.2 dokola) |
|---|---|---|
| Hlasitost | **HLA0–HLA5** | 0 (vypnuto) → 1 → … → 5 (max) → 0 |
| Jas | **JAS1–JAS3** | 1 → 2 → 3 → 1 (= jas displeje 1/10, 4/10, 10/10) |
| Jednotka | **Sv.h / dAv. / CPM** | µSv/h → µSv → CPM → µSv/h |
| (další Tl.1) | | zpět do provozu |

- Bez stisku **10 s** → automaticky zpět do provozu.
- Pípnutí se ozve až po změně → v položce hlasitosti je slyšet nová úroveň.
- Poplach saturace hraje vždy naplno, i při hlasitosti 0.
- Výchozí po zapnutí: hlasitost 3, jas 2, µSv/h. Ukládání nastavení do flash zatím není (spolu s ukládáním dávky).

Formát čísel: 0.123 / 12.34 / 123.4 / 1234 (tečka 4. číslice se v číslech nepoužívá, proto je volná pro kontrolku).

## Hardware (12. 12. 2026)
Schéma KiCad: `hardware/kicad-tlacitka/` (`DRBG-01-tlacitka.kicad_sch` + PDF).
- Tlačítka jsou **přímo na hlavní desce**, samostatná deska není. Maska DPS přijde s hlavní deskou.
- Každé tlačítko spíná pin MCU na GND. Pull-up je **interní** v MCU (orientačně 30–50 kΩ), stisk = L, uvolněno = H.
- Žádné další součástky (bez odporů a kondenzátorů). Zákmity ošetří program (orientačně 20–50 ms).
- Tlačítko: mikrospínač **6×6 mm THT**, 4 vývody, vždy 2 a 2 jsou uvnitř spojené. Před osazením ověřit multimetrem, které dvojice to jsou.
- Spoje k tlačítkům vést daleko od VN a od signálu z tvarovače.

| Součástka | Ks | Pozn. |
|---|---|---|
| SW1 MENU (PB5) | 1 | mikrospínač 6×6 mm THT |
| SW2 SET (PA7) | 1 | mikrospínač 6×6 mm THT |
