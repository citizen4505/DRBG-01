# Zdroj vysokého napětí (VN) pro trubici STS-5

Schéma KiCad: `hardware/kicad-zdroj-vn/` (`DRBG-01-zdroj-vn.kicad_sch` + PDF).
Obvod je **přímo na hlavní desce** (stejně jako tvarovač, repro a tlačítka). Zatím bez kódu, jen princip.
Hodnoty bez ověření (datasheet, měření) jsou **orientační**. U tohoto bloku je orientační skoro všechno, protože transformátor si navineš sám a jeho vlastnosti (indukčnost) se zjistí až měřením.

Vychází z tvých podkladů: `navrhy/schema_navrh_01.jpg` (blok „násobič s usměrněním + spínač“), `navrhy/nasobic_napeti.jpg` (zdvojovač) a z nápadu ve STAV.md (feritové jádro z malého flyback trafa, primár 15 z, sekundár 1000–1200 z).

## Úkol
Z napětí **V_SYS (3,0–4,7 V)** vyrobit **VN_400V ≈ 400 V** pro anodu trubice (přes R1–R5 z tvarovače). Trubice bere jen nepatrný proud (µA), takže zdroj může být slabý a malý.

## Zapojení
```
                                     ●
 V_SYS ──R1 22Ω──┬───────────────── T1 primár 15 z ──┐
                 │                                    │
          C1 100µF + C2 100nF                         D (drain)
                 │                                Q1 AO3400A
                GND       PA8 ──R2 100Ω──┬────────── G
                                         │            S
                                       R3 100k        │
                                         │            │
                                        GND          GND

 T1 sekundár ~1100 z:
   ● ──C3 10nF/1kV──┬──D2 UF4007 ─►|──┬─────────────┬──► VN_400V
                    │                  │             │
               D1 UF4007           C4 10nF/1kV   D3 1N5281B (200 V)
               (katoda nahoru,         │             │
                anoda na GND)          │         D4 1N5281B (200 V)
                    │                  │             │   (katody nahoru)
   druhý konec ─────┴──────────────────┴─────────────┴── GND
```
Tři části:
1. **Spínač (Q1):** MCU na **PA8** pouští krátké pulzy (PWM). Při každém pulzu Q1 sepne a primárem T1 teče proud, v jádře se nahromadí energie.
2. **Transformátor (T1):** když Q1 rozepne, energie z jádra se vybije do sekundáru. Poměr závitů 15 : 1100 (~1 : 73) napětí zvedne na stovky voltů.
3. **Zdvojovač + stabilizace:** zapojení z `nasobic_napeti.jpg` (C3, D1, D2, C4). Výstup je součet obou půlvln ze sekundáru (zhruba 2× víc než jedna dioda). **Zenerovy diody D3 + D4 (2× 200 V)** napětí zastropují na **~400 V**: co je navíc, „spálí“ ony.

## Proč takto (rozhodnutí)
- **Oscilátor dělá MCU, ne CD4049:** STM32 má volný časovač, takže odpadá celý IO (U4 v předloze). Kmitočet a střídu jde nastavit v programu bez pájení. To je u vlastního trafa velká výhoda, protože správné hodnoty se najdou až zkoušením.
- **AO3400A místo IRF830:** IRF830 potřebuje na hradle ~10 V. My máme jen 3,3 V z MCU, s tím by se pořádně neotevřel. AO3400A je „logic-level“ (plně sepne už od ~2,5 V, orientačně podle datasheetu) a je to dvojče AO3401A z napájení. Snese 30 V. Díky trafu je na něm jen nízké napětí (VN je až na sekundáru), takže VN tranzistor není potřeba.
- **Primár jen jedno vinutí 15 z:** nápad ve STAV.md počítá s 2× 15 z. To je pro dvojčinné zapojení (dva tranzistory). Jednočinné (jeden tranzistor) je jednodušší a stačí jedno vinutí. Kdyby primárem tekl moc velký proud, druhé vinutí 15 z se zapojí do série (30 z) a proud klesne.
- **Zdvojovač místo samotné diody:** z obou půlvln vytěží víc napětí, takže sekundár může mít méně závitů. Polarita vinutí nevadí (zdvojovač sečte obě půlvlny).
- **Stabilizace Zenerkami (jako v předloze, D6–D8):** nejjednodušší možná, žádná zpětná vazba do MCU. Nevýhoda: trochu energie se zbytečně spálí v Zenerkách. Při malé střídě PWM je to zanedbatelné (orientačně jednotky mW). Předloha má 500 V (pro LND712), STS-5 chce ~400 V, proto 2× 200 V místo 100 + 200 + 200 V.
- **R1 22 Ω + C1:** kondenzátor dodává krátké proudové špičky primáru, R1 brání tomu, aby rušení ze spínání šlo do V_SYS (displej, MCU). Zároveň je to **pojistka**: kdyby se program zasekl s PA8 trvale v H, R1 omezí proud na ~0,2 A (místo ampérů zkratem přes primár).
- **R3 100k (hradlo → GND):** po zapnutí a při resetu je PA8 nezapojený vstup. R3 drží Q1 zavřený, aby primár nebyl zkrat.

## Součástky a proč
| Součástka | Hodnota | Proč |
|---|---|---|
| R1 | 22 Ω, 0,5 W | odrušení V_SYS + omezení proudu při poruše (viz výše). Úbytek při běžném odběru ~0,1–0,2 V (orientačně) |
| C1 | 100 µF / 10 V elektrolyt | zásobník energie pro pulzy primáru |
| C2 | 100 nF keramický | rychlé špičky (vysoké kmitočty) |
| T1 | vlastní trafo, feritové jádro z malého flyback trafa | primár **15 z** drátem 0,3 mm, sekundár **~1100 z** drátem ~0,1 mm (orientačně). Sekundár vinout po vrstvách a mezi vrstvy dát izolační pásku (mezi vrstvami jsou stovky V). Primár a sekundár také oddělit páskou |
| Q1 | AO3400A (N-MOSFET, SOT-23, 30 V) | spínač, logic-level |
| R2 | 100 Ω | do hradla: zpomalí hrany, méně rušení, chrání PA8 |
| R3 | 100k | drží Q1 zavřený, když MCU nebudí PA8 |
| C3, C4 | 10 nF / **1 kV** keramický | zdvojovač. Napětí kondenzátorů s rezervou (na C4 je 400 V) |
| D1, D2 | UF4007 (rychlá dioda 1000 V) | zdvojovač. Obyčejná 1N4007 (jako v předloze) je pomalá, při kmitočtu jednotek kHz by orientačně fungovala také, ale s ztrátami |
| D3, D4 | 1N5281B (Zenerova 200 V, 0,5 W, DO-35) | 2× v sérii = **400 V** (±5 % → 380–420 V, v plató STS-5) |

## Přiřazení pinu
- **PA8 = TIM1_CH1** (časovač TIM1 umí PWM hardwarově, procesor se o nic nestará). PA8 je volný (blokové schéma v0.1 ho mělo pro repro, to je přesunuté na PB6).
- TIM2 se nepoužije, protože ten počítá pulzy z PA0 (viz tvarovač).
- Pro pozdější program: TIM1 je „pokročilý“ časovač, kromě běžného nastavení PWM je potřeba zapnout bit **MOE** (jinak výstup mlčí).

## Výchozí nastavení PWM (orientačně, doladit měřením)
| Parametr | Hodnota | Proč |
|---|---|---|
| Kmitočet | **5 kHz** (perioda 200 µs) | mimo nejcitlivější pásmo sluchu by bylo lepší > 15 kHz, ale vlastní trafo s velkým počtem závitů bývá pomalé. Začít na 5 kHz, pak zkusit víc |
| Sepnutí (t_on) | **10 µs** (střída 5 %) | při indukčnosti primáru ~0,3 mH (odhad) naroste proud na ~0,13 A. To stačí s velkou rezervou |
| Max. střída v programu | **20 %** | pojistka: trafo musí mít čas se vybít, jinak se jádro přesytí |

Jak doladit: začít s malým t_on a zvětšovat, dokud trubice nezačne spolehlivě počítat pozadí. Pak přidat ~20 % rezervu. Menší t_on = menší odběr z baterie.

## Odběr (orientačně)
Energie jednoho pulzu ~3 µJ × 5000 /s ≈ 15 mW → z článku orientačně **5–10 mA**. To je méně než odhad 10–20 mA v `DRBG-01 Napajeni.md`. Přepočítat po změření.

## Bezpečnost
- **400 V kope!** Proud je malý, ale kondenzátory C3/C4 drží napětí i po vypnutí (trubice přestane vést až pod ~300 V, takže na C4 zůstane orientačně až 300 V dlouhé minuty).
- Před sahaním do obvodu **vybít VN_400V** přes odpor 1 MΩ na GND (držet odpor izolovanou pinzetou / krokosvorkou, ne prsty).
- Na desce: spoje VN co nejkratší, **izolační vzdálenost ≥ 2 mm** (lépe 3 mm) od ostatních spojů. Sekundár, C3, C4, D1–D4 dát k sobě a daleko od MCU a displeje.
- Na nepájivém poli VN zkoušet opatrně: kontaktní pole mají malé vzdálenosti, VN raději zapojit „do vzduchu“ (letmo pájené) vedle pole.

## Ověření (krok za krokem)
1. **Trafo samostatně:** změřit odpor vinutí (primár desetiny Ω, sekundár desítky až stovky Ω, orientačně). Zkontrolovat, že mezi primárem a sekundárem není spojení (∞).
2. **Spínač bez trafa:** místo primáru dát LED + 1k na V_SYS → při PWM z PA8 svítí slabě, PA8 = L → nesvítí.
3. **S trafem, bez zdvojovače:** osciloskopem změřit napětí na drainu Q1. Pokud jsou na něm špičky **nad 25 V** (únik rozptylovou indukčností), přidat mezi drain a GND Zenerovu diodu 18–24 V nebo RC člen (doplním).
4. **Výstup:** běžný multimetr (vnitřní odpor 10 MΩ) VN silně zatíží a ukáže méně, než tam je. Měřit buď přes předřadný odpor (např. 10× 10 MΩ v sérii = 100 MΩ, pak údaj × 11), nebo spoléhat na Zenerky a ověřit to tím, že trubice počítá.
5. **S trubicí:** spočítat pulzy pozadí za 10 min (~15–30 /min, orientačně, viz tvarovač). Měnit t_on: počet by se v plató neměl moc měnit. Pak změřit odběr z V_SYS a zapsat sem.

## Součástky (jen zdroj VN)
| Ks | Součástka | Pozn. |
|---|---|---|
| 1 | feritové jádro (malé flyback trafo) + drát 0,3 mm a ~0,1 mm, izolační páska | T1 |
| 1 | AO3400A (SOT-23) | Q1 |
| 2 | UF4007 | D1, D2 |
| 2 | 1N5281B (Zener 200 V, DO-35) | D3, D4 |
| 2 | 10 nF / 1 kV keramický | C3, C4 |
| 1 / 1 | 100 µF/10 V / 100 nF | C1 / C2 |
| 1 / 1 / 1 | 22 Ω 0,5 W / 100 Ω / 100k | R1 / R2 / R3 |
