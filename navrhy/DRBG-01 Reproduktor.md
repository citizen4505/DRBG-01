# Budič reproduktoru 100 Ω

Schéma KiCad: `hardware/kicad-reproduktor/` (`DRBG-01-reproduktor.kicad_sch` + PDF).
Obvod je **přímo na hlavní desce** (stejně jako tlačítka). Zatím bez kódu, jen princip. Neověřené hodnoty jsou **orientační**.

## Zapojení
```
 V_SYS ──┬───────┬────────┬──────────┐
         │       │        │ K        │
   C1 100µF  C2 100nF   D1 1N4148   LS1 repro 100 Ω
         │       │        │ A        │
        GND     GND       └────┬─────┘
                               │ C
 PB6 ──R1 1k──┬────────────B  Q1 BC337 (NPN)
              │                │ E
            R2 10k            GND
              │
             GND
```
- **PB6 = H** → Q1 sepne → proud teče V_SYS → repro → Q1 → GND. **PB6 = L** → ticho.
- Proč tranzistor: repro bere orientačně 30–50 mA, pin MCU smí max. 25 mA.
- Proč z **V_SYS** (3,0–5 V) a ne z 3,3 V: proudové pulzy nezatěžují stabilizátor na Blue Pill a repro je hlasitější.

## Součástky a proč
| Součástka | Hodnota | Proč |
|---|---|---|
| Q1 | BC337 (NPN, 800 mA) | Spíná repro. Doplněk k BC327 z displeje, stačí jeden typ v šuplíku. BC547 (100 mA) by šel taky, ale je blíž limitu. |
| R1 | 1k | Omezuje proud do báze: (3,3 − 0,75) / 1k ≈ **2,5 mA** → vynucené zesílení ~20, Q1 spolehlivě sepne (orientačně). |
| R2 | 10k | Báze–GND: po resetu pin MCU plave, R2 drží Q1 zavřený (repro po zapnutí nebzučí). |
| D1 | 1N4148 | Repro je cívka. Při vypnutí vznikne napěťová špička, dioda ji svede zpět do V_SYS a chrání Q1. Katoda (proužek) na V_SYS! |
| C1 | 100 µF / 10 V elektrolyt | Zásobník pro proudové pulzy repro, aby neposkakovalo V_SYS (MCU, VN modul). Pozor na polaritu. |
| C2 | 100 nF keramický | Totéž pro rychlé špičky. |
| LS1 | repro 100 Ω | Připojený vodiči na 2pinovou lištu na desce. |

C1, C2 a D1 umístit co nejblíž Q1 a liště LS1.

## Řízení z MCU (princip pro pozdější program)
- **PB6 = TIM4_CH1** → časovač umí PWM hardwarově, procesor se o tón nestará.
- **Kmitočet PWM = výška tónu** (orientačně 2–4 kHz, vyzkoušet, kde repro hraje nejhlasitěji).
- **Střída PWM = hlasitost** (HLA0–HLA5): HLA0 = 0 % (ticho) … HLA5 = 50 % (max.). Konkrétní kroky doladit poslechem, závislost není lineární.
- **Klapnutí** = krátký pulz tónu (orientačně 1–5 ms) při každém impulzu z trubice.
- **Poplach saturace** = trvalý přerušovaný tón na plnou hlasitost.
- Program musí PB6 po každém zvuku nechat v **L**. Trvalé H by pustilo stejnosměrný proud cívkou → repro se zbytečně hřeje a vybíjí baterii.

## Proudy a výkon (orientačně)
| V_SYS | Proud při sepnutí | Výkon repro při střídě 50 % |
|---|---|---|
| 3,0 V (vybitý článek) | ~28 mA | ~0,04 W |
| 4,2 V (nabitý článek) | ~40 mA | ~0,08 W |
| 5,0 V (ze svorek) | ~48 mA | ~0,12 W |

- Výpočet: (V_SYS − 0,2 V na Q1) / 100 Ω. Výkon = I² × 100 Ω × střída.
- Malé 100Ω repro mívá 0,1–0,25 W → ověřit na štítku / v datasheetu repro.
- Při 5 V je o něco hlasitější než z baterie (to je v pořádku). Kdyby bylo moc hlasité nebo se hřálo, stačí do série s repro přidat odpor 47 Ω.
- Průměrný odběr při klapání je zanedbatelný (krátké pulzy). Jen poplach odebírá orientačně 10–25 mA.

## Přiřazení pinu
- **PB6** (podle `DRBG-01 Tlacitka.md`, kde PB6/PB7 byly vyhrazené pro piezo). Pro repro stačí jeden pin → **PB7 se uvolní**.
- Starší blokové schéma (v0.1) uvádí PA8 – je překonané.

## Ověření na nepájivém poli
1. Zapojit bez MCU, místo PB6 dát drátek na 3,3 V → repro jednou cvakne (stejnosměrný proud, jen na okamžik).
2. Změřit proud repro (ampérmetr do série) → má vyjít cca 30–50 mA podle V_SYS.
3. Připojit MCU, zkusit PWM 2–4 kHz a střídy 5–50 % → zapsat sem, které střídy odpovídají HLA1–HLA5.
