# Displej 4× 7 segmentů FYQ-5641BUHR-21 – zapojení a multiplex

Sloučeno z `DRBG-01 Displej-7seg.md` a `DRBG-01 Multiplex displeje.md` (11. 12. 2026).
Schémata KiCad a maska DPS: `hardware/kicad-displej/` (`DRBG-01-deska-displeje.*` = deska displeje, `DRBG-01-displej.*` = obvody na hlavní desce, `DRBG-01 Deska displeje - maska 1-1.pdf` = maska k leptání).
Zatím bez kódu, jen princip. Neověřené hodnoty jsou označené jako **orientační**.

## 1. Displej (podle datasheetu Foryard FYQ-5641A/BX-XX, ke stažení u výrobce)
- 0,56", 4 číslice, **společná anoda** (B), Ultra Hi Red AlGaInP 640 nm, 30–60 mcd @ 20 mA.
- Vf typ. **1,9 V**, max. 2,5 V (@ 20 mA). Max. trvalý proud segmentu **30 mA**, pulzní 150 mA (střída 1/10, 1 kHz).

| Pin | Funkce | Pin | Funkce |
|---|---|---|---|
| 1 | E | 12 | DIG1 |
| 2 | D | 11 | A |
| 3 | DP | 10 | F |
| 4 | C | 9 | DIG2 |
| 5 | G | 8 | DIG3 |
| 6 | DIG4 | 7 | B |

Pin 1 = vlevo dole při pohledu zepředu (tečky dole). Ověřeno z datasheetu, přesto doporučeno diodovým testem multimetru.

## 2. Přiřazení pinů MCU
- Segmenty **PB8–PB15** (souvislý blok → jeden zápis do registru BSRR nastaví všech 8 najednou).
- Číslice **PA3–PA6**.
- Obě strany jsou aktivní v nule: segment svítí při L, číslice je zapnutá při L (PNP sepne).

## 3. Obvody na hlavní desce

### Konektor J2 „DISP“ (protikus J1, 1×12, rozteč 2,54 mm)
Pořadí musí sedět 1:1 s J1 na desce displeje (není abecední, aby se na jednostranné desce spoje nekřížily).

| J2 | Displej (pin) | Na hlavní desce |
|---|---|---|
| 1 | DIG1 (12) | kolektor Q1 (báze přes 560 Ω z PA3) |
| 2 | A (11) | 100 Ω ← PB8 |
| 3 | F (10) | 100 Ω ← PB13 |
| 4 | E (1) | 100 Ω ← PB12 |
| 5 | D (2) | 100 Ω ← PB11 |
| 6 | DP (3) | 100 Ω ← PB15 |
| 7 | C (4) | 100 Ω ← PB10 |
| 8 | G (5) | 100 Ω ← PB14 |
| 9 | DIG4 (6) | kolektor Q4 (báze přes 560 Ω z PA6) |
| 10 | DIG2 (9) | kolektor Q2 (báze přes 560 Ω z PA4) |
| 11 | DIG3 (8) | kolektor Q3 (báze přes 560 Ω z PA5) |
| 12 | B (7) | 100 Ω ← PB9 |

### Spínání číslic (4× stejně, Q1–Q4)
```
 +3,3 V ──┬──────────┬───────────────┐
          │          │               │
        10k        E │            C1 100 nF   C2 10 µF
          │      ┌───┴───┐           │           │
 PAx ─560Ω─┴─────┤B BC327│          GND         GND
                 └───┬───┘
                   C │
                     └──► J2 DIGx (společná anoda)
```
- PAx = L → PNP sepne → číslice dostane +3,3 V. PAx = H → vypnuto.
- **10k B–E**: po resetu jsou piny MCU plovoucí, odpor drží tranzistor zavřený (displej nesvítí naprázdno).
- **C1 + C2** jednou pro celý displej, co nejblíž emitorům Q1–Q4. Pokrývají proudové špičky ~80 mA při přepínání číslic.

### Segmenty (8×)
```
 PBx ──100 Ω──► J2 segment      (PB8–PB15 → A, B, C, D, E, F, G, DP)
```
- Odpor je **povinný** v každém segmentu. Jeden společný odpor nestačí (jas by se měnil podle počtu svítících segmentů).
- Vodiče displeje vést daleko od VN (HV) a od signálu z tvarovače.

### Součástky (hlavní deska, jen displej)
| Ks | Součástka | Pozn. |
|---|---|---|
| 8 | odpor 100 Ω | segmenty |
| 4 | BC327 (PNP) | číslice; BC557 (100 mA) je na hraně |
| 4 | odpor 560 Ω | báze |
| 4 | odpor 10k | B–E |
| 1 | 100 nF keramický | 3,3 V |
| 1 | 10 µF | 3,3 V |
| 1 | dutinková lišta 1×12 | nebo kabel k J1 |

## 4. Jak multiplex funguje
V jednom okamžiku svítí **jen jedna číslice**. MCU je střídá dokola tak rychle, že oko vidí všechny čtyři najednou.

### Krok přepnutí (vždy v tomto pořadí, brání „duchům“)
1. Vypnout všechny číslice (PA3–PA6 = H).
2. Zapsat segmenty další číslice na PB8–PB15 (jeden zápis).
3. Zapnout novou číslici (její PAx = L).

Kdyby se segmenty přepsaly dřív, než zhasne stará číslice, na sousední pozici by slabě prosvítal cizí znak.

### Časování (jeden časovač, přerušení 10 kHz)
- Časovač (např. TIM3) vyvolá přerušení každých **100 µs**.
- **10 tiků = 1 ms = slot jedné číslice.** 4 sloty = 4 ms = celý snímek → **250 Hz** obnovovací frekvence (bez blikání).
- Na začátku slotu (tik 0) proběhne přepnutí podle kroků výše.
- **Jas** = kolik tiků z 10 číslice svítí, pak se zhasne do konce slotu:

| Nastavení | Tiků svítí | Střída celkem |
|---|---|---|
| JAS1 | 1 z 10 | 1/40 |
| JAS2 | 4 z 10 | 4/40 |
| JAS3 | 10 z 10 | 1/4 |

- Proč tahle varianta: nejjednodušší (jeden časovač, jeden čítač). Zátěž CPU při 72 MHz orientačně ~1–2 %.
- Přerušení displeje má **nižší prioritu** než vstup z GM trubice, aby se nepromeškal impulz.
- Pokud by při JAS3 byli vidět duchové, stačí max. jas omezit na 9 z 10.

### Data pro multiplex
- Hlavní program připraví 4 bajty „co má být na které pozici“ (vzor segmentů včetně tečky).
- Přerušení je jen posílá na displej. Výpočty a formátování čísel se v přerušení nedělají.

## 5. Proudy a odběr (orientačně)
- Segment špičkově: (3,3 − 0,15 Vce − 1,85 Vf − 0,35 pin) / 100 Ω ≈ **9–10 mA**. Limit displeje 30 mA trvale.
- Číslice špičkově (znak „8.“): 8 × 10 mA ≈ **80 mA** přes BC327 (max. 800 mA).
- Báze BC327: (3,3 − 0,8) / 560 ≈ **4,5 mA** z PAx (vynucené zesílení ~18).
- MCU: max. 25 mA na pin, součet všech pinů 150 mA → 8 × 10 mA = 80 mA OK.
- **Odběr displeje** (průměr, všechny segmenty „8.8.8.8.“): JAS3 ~**20 mA**, JAS2 ~8 mA, JAS1 ~2 mA. Běžná čísla méně.
- 3,3 V dodává stabilizátor na Blue Pill (viz `DRBG-01 Napajeni.md`), samostatný MCP1700 se nepoužije.

**Vyřešený rozpor:** dříve uváděný odběr ~50 mA (a z něj výdrž 18650 2500 mAh ~30 h při plném jasu, ~50 h při jasu 4/10) byl hrubý odhad s rezervou. Výpočet ze střídy 1/4 dává nejvýš ~20 mA. Platí ~20 mA, ale je třeba ho **ověřit měřením**. Výdrž baterie přepočítat až po změření odběru celého přístroje.

## 6. Ověření na nepájivém poli
1. Zapojit jen jednu číslici (Q1 + 8× 100 Ω) a ručně (drátkem na GND místo MCU) rozsvítit segmenty → ověřit piny a polaritu.
2. Změřit proud jedním segmentem (ampérmetr do série) → má vyjít cca 8–12 mA.
3. Teprve pak připojit MCU a všechny 4 číslice.
4. Změřit odběr celého displeje při JAS1–3 a zapsat sem.
