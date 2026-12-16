# Tvarovač pulzů z trubice STS-5

Schéma KiCad: `hardware/kicad-tvarovac/` (`DRBG-01-tvarovac.kicad_sch` + PDF).
Obvod je **přímo na hlavní desce** (stejně jako repro a tlačítka). Zatím bez kódu, jen princip. Neověřené hodnoty jsou **orientační**.

## Úkol tvarovače
Trubice při každém zachyceném kvantu gama na okamžik vede (výboj). Tvarovač z toho udělá čistý logický pulz **0 / 3,3 V** pro **PA0**, který MCU spočítá.

## Zapojení
```
 VN_400V ──R1─R2─R3─R4─R5 (5× 1M)──┐
                                    │ A (anoda)
                 V1 STS-5
                    │ K (katoda)
                    ├──R7 10k──┐            +3,3 V
                    │          │               │
                  R6 100k      │              R8 10k
                    │          │               │
                   GND         │               ├────► PA0
                               │             C │
                               └───────────B  Q1 2N2222A (NPN)
                                               │ E
                                              GND
```
1. **Klid:** trubice nevede, na R6 je 0 V, Q1 je zavřený → R8 drží **PA0 = H** (3,3 V).
2. **Výboj:** trubicí proteče krátký proud → na R6 vznikne kladný pulz (orientačně jednotky V) → přes R7 teče proud do báze → Q1 sepne → **PA0 = L**.
3. Po výboji (orientačně desítky až stovky µs) se Q1 zavře → PA0 zpět v H.

**Jeden pulz z trubice = jedna sestupná hrana na PA0.** Signál je obrácený (aktivní v L), program počítá sestupné hrany.

## Proč takto
- **Snímání na katodě** (ne na anodě): na katodě je pulz už blízko země, takže stačí jeden tranzistor a žádný VN kondenzátor. Na anodě by byl potřeba kondenzátor na 400 V+.
- **Jeden NPN tranzistor:** nejjednodušší obvod, který udělá z „nějakého“ pulzu čisté 0 / 3,3 V a zároveň oddělí trubici od MCU.
- **Kolektor jen na 3,3 V:** PA0 nesnese 5 V, takže výstup nikdy nepřekročí 3,3 V.
- **Bez kondenzátorů:** krátké rušivé jehly odfiltruje vstupní filtr časovače v MCU (TIM2, nastavení ICF). Kdyby to nestačilo, lze přidat 1 nF z PA0 na GND.
- **Bezpečné i při poruše:** při průrazu trubice omezí proud R1–R5 na < 0,1 mA (400 V / 5 MΩ) → na R6 max. ~8 V, R7 omezí proud do báze. Nic se nespálí.

## Součástky a proč
| Součástka | Hodnota | Proč |
|---|---|---|
| R1–R5 | 5× 1 MΩ, 0,25 W, v sérii | Anodový (zatěžovací) odpor, celkem **5 MΩ**. Trubice STS-5 chce 5–10 MΩ (orientačně, viz níže). Omezuje proud trubicí a pomáhá výboj uhasit. Rozdělení na 5 kusů: na každém je max. ~80 V (i při průrazu trubice), takže stačí běžné odpory 0,25 W (snesou orientačně 200–250 V). R5 dát co nejblíž anodě. |
| V1 | STS-5 | GM trubice, upnout do dvou pojistkových držáků (clipů). |
| R6 | 100k | Katodový odpor: na něm vzniká napěťový pulz. Zároveň drží bázi Q1 v klidu u země. |
| R7 | 10k | Odpor do báze: omezuje proud do Q1. Malá hodnota = dost proudu i pro slabé pulzy (orientačně). |
| Q1 | 2N2222A (NPN, TO-92) | Spíná PA0 na GND. Datasheet ke stažení u výrobce. Stačí by i BC337 z repro (pin 1 = C, 2 = B, 3 = E jako tady). |
| R8 | 10k | Pull-up na 3,3 V: drží PA0 v H, když Q1 nevede. Proud při sepnutí jen 0,33 mA. |

**Pozor na vývody Q1:** podle použitého datasheetu je **1 = C, 2 = B, 3 = E**. Jiní výrobci 2N2222A v TO-92 mívají pořadí E-B-C! Před osazením ověřit multimetrem (diodový test: B→E a B→C ukáže ~0,6–0,7 V).

## Trubice STS-5 (orientačně, z webu, ne z originálního datasheetu)
| Parametr | Hodnota |
|---|---|
| Pracovní napětí | 360–440 V (doporučeno ~400 V) |
| Zápalné napětí | 280–330 V |
| Plató | min. 80 V |
| Zatěžovací odpor | 5–10 MΩ |
| Max. četnost | ~2500 pulzů/s |
| Pozadí | ~15–30 pulzů/min (orientačně) |

Zdroj: https://www.pocketmagic.net/tube-sts-5-сtc-5-geiger-tube/

## Přiřazení pinu
- **PA0** – jako v blokovém schématu. PA0 = **TIM2_CH1** i **EXTI0**, takže jde počítat oběma způsoby (rozhodne se až při psaní programu):
  - **TIM2 jako čítač** (sestupné hrany, vstupní filtr ICF) – počítá hardwarově, procesor nic nedělá. Doporučeno.
  - **EXTI0 přerušení** na sestupnou hranu – jednodušší na pochopení, při každém pulzu se spustí funkce (klapnutí repro).
- **Saturace:** když je PA0 trvale v **L** (déle než orientačně 10 ms), trubice je v trvalém výboji → program zobrazí **-OL-** (viz `DRBG-01 Tlacitka.md`).

## Na desce
- Spoje VN, R1–R5 a anody **co nejkratší** a daleko od ostatních spojů (VN pozor na izolační vzdálenosti, orientačně ≥ 2 mm).
- Signál K a PA0 vést daleko od displeje a tlačítek (multiplex displeje ruší).
- GND tvarovače spojit s GND MCU.

## Ověření na nepájivém poli
1. **Bez trubice:** do bodu K (horní konec R6) přivést přes odpor 10k signál z **PB1** (simulátor pulzů), nebo jen krátce drátek z 3,3 V přes 10k → PA0 musí spadnout do L (měřit multimetrem / LED).
2. **S trubicí** (VN zdroj zatím nenavržen): osciloskopem změřit pulz na K (amplituda) a na PA0 (délka) → zapsat sem.
3. Spočítat pulzy za 10 min a porovnat s pozadím (~15–30 /min, orientačně).
4. Kdyby pulzy chyběly (slabá amplituda): zvětšit R6 (např. 220k). Kdyby PA0 nedosahovalo L: zmenšit R7.
