# Napájení

Schéma KiCad: `hardware/kicad-napajeni/` (`DRBG-01-napajeni.kicad_sch` + PDF).
Obvod je **na hlavní desce** (maska DPS až s hlavní deskou). Vychází z blokového schématu v0.1, aktuální stav je v `DRBG-01 blokové schéma v0.2.pdf`. Zatím bez kódu.
Hodnoty bez ověření (datasheet, měření) jsou **orientační**.

## Princip (energie teče zleva doprava)
```
 banánky 5–20 V ─F1─D1─┬─ U1 buck 5 V ─ VIN5 ─┬─ TP4056 ── B+ (článek 18650 + ochrana DW01A/FS8205A)
                       D2 TVS                  │                │
                                               D3              Q2 (P-MOSFET)
                                               └──── VSW ───────┘
                                                      │
                                                  SW1 vypínač
                                                      │
                                                    V_SYS ── Blue Pill pin 5V (→ 3,3 V), repro, VN modul
```
- **Svorky připojené:** přístroj jede z VIN5 přes D3, Q2 je zavřený → článek se nabíjí **bez zátěže** (nabíječ správně pozná konec nabíjení).
- **Svorky odpojené:** Q2 sepne → přístroj jede z článku.
- **SW1 vypnuto:** V_SYS odpojen, článek se přesto nabíjí.

## Bloky
### A) Vstup
| Součástka | Hodnota | Proč |
|---|---|---|
| J3, J4 | banánky + / − | napájení i nabíjení, žádné USB |
| F1 | PTC pojistka 1,1 A (hold) | vratná, při zkratu/poruše se sama rozpojí. Vstupní proud při 5 V je až ~0,7 A (orientačně) |
| D1 | 1N5822 (Schottky 3 A) | ochrana proti přepólování. Jen jedna součástka, ztráta ~0,3–0,4 V nevadí |
| D2 | P6KE24A (TVS) | srazí napěťové špičky. Při 20 V ještě nevede (Vrwm 20,5 V), orientačně |
| U1 | hotový modul MP1584 (buck) | 5–20 V → **5,0 V** (VIN5). TP4056 snese max. 8 V, proto měnič. **Trimrem nastavit 5,0 V PŘED připojením!** |

Při 5 V na svorkách měnič nesnižuje, jen propustí ~4,3–4,6 V (orientačně). TP4056 i tak nabíjí (min. 4,0 V), jen pomaleji. Na plnou rychlost je lepší adaptér 9–12 V. (Odpověď na otázku 2 z blokového schématu.)

### B) Nabíječ TP4056 (podle datasheetu TP4056, ke stažení u výrobce)
| Součástka | Hodnota | Proč |
|---|---|---|
| R1 (PROG) | 2k | nabíjecí proud **580 mA** (tabulka v datasheetu). 18650 (orientačně 2500 mAh) nabije za ~5 h. TP4056 se méně hřeje než při 1 A |
| C1, C2 | 10 µF | na VCC a BAT, podle datasheetu |
| TEMP | na GND | vypne hlídání teploty (článek nemá NTC čidlo) |
| CE | na VCC | nabíječ trvale povolen |
| LED1 + R2 1k | červená | svítí = nabíjí |
| LED2 + R3 1k | zelená | svítí = nabito |
| ~CHRG → **PB7** | | MCU pozná nabíjení (tečka 4. číslice bliká). PB7 snese 5 V, interní pull-up |

LED jsou potřeba, protože se nabíjí i při vypnutém přístroji (MCU nic neukáže).
Pozor: spodní ploška (EP) TP4056 připájet na GND (chlazení).

### C) Článek a ochrana (zapojení podle datasheetu DW01A)
| Součástka | Hodnota | Proč |
|---|---|---|
| BT1 | Li-ion 18650 v držáku | |
| U3 | DW01A | hlídá přebití **4,3 V**, podvybití **2,4 V**, nadproud a zkrat (datasheet) |
| Q1 | FS8205A (2× N-MOSFET) | spínače ochrany v záporném vodiči. OD → G1 (vybíjení), OC → G2 (nabíjení) |
| R4 + C3 | 100 Ω + 100 nF | filtr napájení DW01A (datasheet) |
| R5 | 1k | snímání proudu CS (datasheet) |
| TD | nezapojeno | testovací pin |

- **B−** = záporný pól článku. **GND celého přístroje = P− (S2 tranzistoru Q1)**, ne B−!
- Na nepájivé pole lze místo bloků B + C použít hotový modul „TP4056 s ochranou“ (obsahuje přesně TP4056 + DW01A + FS8205A). Má ale R_PROG 1,2k = 1 A.

### D) Sdílení zátěže a vypínač
| Součástka | Hodnota | Proč |
|---|---|---|
| D3 | 1N5822 | VIN5 → přístroj, zpět neprotéká (článek nenapájí měnič) |
| Q2 | AO3401A (P-MOSFET, SOT-23) | spíná článek na přístroj, když chybí VIN5. Gate = VIN5 |
| R7 | 100k | bez VIN5 stáhne gate k zemi → Q2 sepne |
| SW1 | posuvný vypínač (SPDT, 3. vývod volný) | úplné odpojení V_SYS |
| C5 | 10 µF | blokování V_SYS u zdroje |

- V_SYS: z článku 3,0–4,2 V, ze svorek ~4,7 V (při 5 V na svorkách ~4,1 V), orientačně.
- Vypínač: posuvný, potvrzeno uživatelem 13. 12. 2026.

### E) Měření napětí článku
- **R6 + R8 2× 470k** (dělič 1:2) + **C4 100 nF** → **PA1** (ADC1_IN1). 4,2 V → 2,1 V.
- Odběr děliče ~4,5 µA (zanedbatelné, i ve vypnutém stavu). C4 dovolí velké odpory (ADC si náboj vezme z kondenzátoru).

## 3,3 V pro MCU: stabilizátor na Blue Pill (rozhodnutí)
- V_SYS jde na **pin 5V** Blue Pill, jeho stabilizátor vyrobí 3,3 V (pin 3.3 → displej, viz `DRBG-01 Display.md`).
- **Proč ne vlastní:** žádné součástky navíc. Odběr z 3,3 V je průměrně ~50 mA, špičky ~110 mA (MCU ~30 + displej až 80), orientačně. To stabilizátor na Blue Pill zvládne. Zmínka o MCP1700 v `DRBG-01 Display.md` tím odpadá.
- **Ověřit:** přečíst označení stabilizátoru na Blue Pill (SOT-23 u pinu 5V) a dohledat max. proud. Musí být aspoň 150 mA.
- Pod ~3,4 V článku je 3,3 V o něco nižší. MCU běží od 2,0 V, displej jen mírně ztmavne.

## Pozor
- **Na Blue Pill nikdy nepřipojovat USB, když je zapojený článek.** USB 5 V by přes pin 5V a sepnutý Q2 nabíjelo článek bez nabíječe. Programovat přes ST-Link.
- Pro pozdější program: napětí článku přepočítat přes vnitřní referenci MCU (VREFINT), protože 3,3 V při slabém článku klesá a ADC by měřil špatně. Pod ~3,0 V (orientačně) zobrazit „vybito“, DW01A odpojí až při 2,4 V.

## Odběr a výdrž (orientačně, ověřit měřením)
| Spotřebič | Odběr |
|---|---|
| Blue Pill (72 MHz, vč. LED na desce) | ~30 mA |
| Displej | ~8 mA (JAS2), max. ~20 mA (JAS3) |
| Repro | klapání zanedbatelné, poplach 10–25 mA |
| VN modul | neznámý, odhad 10–20 mA (závisí na modulu) |
| **Celkem běžně** | **~50–70 mA** |

Výdrž 18650 2500 mAh: ~35–50 h. Přepočítat po změření.

## Součástky (hlavní deska, jen napájení)
| Ks | Součástka | Pozn. |
|---|---|---|
| 2 | banánková zdířka | červená +, černá − |
| 1 | PTC 1,1 A | F1 |
| 2 | 1N5822 | D1, D3 |
| 1 | P6KE24A | D2 |
| 1 | modul MP1584 | U1 |
| 1 | TP4056 (SOP-8 s EP) | U2 |
| 1 | DW01A (SOT-23-6) | U3 |
| 1 | FS8205A (TSSOP-8) | Q1 |
| 1 | AO3401A (SOT-23) | Q2 |
| 1 | posuvný vypínač | SW1 |
| 1 | držák 18650 + článek | BT1 |
| 2 | LED 3 mm | červená, zelená |
| 3 | 10 µF | C1, C2, C5 |
| 2 | 100 nF | C3, C4 |
| 1 / 1 / 2 / 1 / 1 / 2 | 2k / 100 Ω / 1k / 1k / 100k / 470k | R1 / R4 / R2+R3 / R5 / R7 / R6+R8 |

## Ověření na nepájivém poli
1. MP1584 samotný: nastavit 5,0 V multimetrem, bez zátěže.
2. Přepólování: zdroj s omezením proudu (~100 mA) zapojit obráceně → nesmí téct proud.
3. Nabíjení: změřit proud do článku (ampérmetr do série) → orientačně 0,5–0,6 A. Červená svítí, po nabití zelená.
4. Sdílení: se svorkami V_SYS ~4,7 V, bez svorek V_SYS ≈ napětí článku. Přepínání nesmí resetovat MCU.
5. PA1: změřit polovinu napětí článku.
6. Změřit odběr celého přístroje a zapsat sem.
