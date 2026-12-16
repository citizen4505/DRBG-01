# STAV projektu
## Hotovo
- Návrh DPS displeje (50 × 30 mm, jednostranná): schéma a maska k leptání v `hardware/kicad-displej/`.
- DPS displeje vyrobena a ověřena (12.12., bez chyb).
- Tlačítka MENU (PB5) a SET (PA7): schéma v `hardware/kicad-tlacitka/` (PDF schématu ještě s PB0, přeexportovat).
## Rozpracováno
- Budič repro 100 Ω: návrh a schéma hotové (`navrhy/DRBG-01 Reproduktor.md`, `hardware/kicad-reproduktor/`), čeká na ověření na nepájivém poli.
- Napájení: návrh a schéma hotové (`navrhy/DRBG-01 Napajeni.md`, `hardware/kicad-napajeni/`), čeká na ověření na nepájivém poli.
- Tvarovač pulzů z trubice: návrh a schéma hotové (`navrhy/DRBG-01 Tvarovac.md`, `hardware/kicad-tvarovac/`), čeká na ověření na nepájivém poli.
- Firmware pro test periferií (displej, repro, tlačítka): napsaný v `firmware/` (C bez HAL, Makefile), čeká na nahrání a ověření na nepájivém poli. Postup testu: `firmware/README.md`.
## Rozhodnutí
- Deska displeje: displej uprostřed, jen jeden konektor J1 1×12 dole, 4× M3 v rozích.
- Na desce displeje nejsou odpory: 8× 100 Ω, BC327 a kondenzátory jsou na hlavní desce.
- Pořadí pinů J1 zvoleno tak, aby se spoje nekřížily (bez propojek).
- Maska jako negativ pro fotocitlivou fólii vytvrzovanou osvitem (měď průhledná, tisk bez zrcadlení).
- Repro na PB6 (TIM4_CH1, PWM), BC337 + R1 1k / R2 10k, napájení z V_SYS, dioda 1N4148, 100 µF + 100 nF. PB7 je využitý pro CHRG (viz napájení).
- MENU přesunuto z PB0 na PB5 (14. 12.): použitá deska Blue Pill nemá PB0 vyvedený. PB5 je volný, bez vazby na JTAG.
- Tlačítka přímo na hlavní desce, spínají na GND, interní pull-up, žádné další součástky.
- Firmware: C bez HAL (přímo registry), překlad `arm-none-eabi-gcc` + Makefile, nahrání `st-flash`. Multiplex na TIM3 10 kHz, repro PWM na TIM4, SysTick 1 ms pro tlačítka a délky tónů.
- Napájení: vstup 5–20 V přes modul MP1584 (5 V), TP4056 580 mA, ochrana DW01A + FS8205A, sdílení zátěže přes AO3401A, posuvný vypínač na V_SYS, 3,3 V ze stabilizátoru Blue Pill. PA1 = napětí článku, PB7 = CHRG.
- Tvarovač: pulz z katody STS-5 (R1–R5 5× 1M 0,25 W anodový, R6 100k katodový) → R7 10k → 2N2222A, pull-up R8 10k na 3,3 V → PA0. Klid H, pulz L (sestupná hrana), trvale L = saturace.
## Známé chyby
- zatím žádné
## Další krok
- Osazení projektu na nepájivé pole
## Nápady
- Využití fotorezistoru pro snímání okolní intenzity osvětlení a na základě měření této veličiny, upravovat jas displeje v reálném čase [ZAMÍTNUTO]
- Pro zdroj 400V použít feritové jádro malého flyback transformátoru, kde primár bude mít 2 x 15 závitů vodičem 0.3mm a sekundár cca. 1000 až 1200 závitů.
- Přidat do projektu sluchátkový výstup. Hlasitost sluchátek se bude nastavovat zvlášť od hlasitosti reproduktoru.
