# STAV projektu
## Hotovo
- Návrh DPS displeje (50 × 30 mm, jednostranná): schéma a maska k leptání v `hardware/kicad-displej/`.
- DPS displeje vyrobena a ověřena (12.12., bez chyb).
- Tlačítka MENU (PB0) a SET (PA7): schéma v `hardware/kicad-tlacitka/`.
## Rozpracováno
- Budič repro 100 Ω: návrh a schéma hotové (`navrhy/DRBG-01 Reproduktor.md`, `hardware/kicad-reproduktor/`), čeká na ověření na nepájivém poli.
- Napájení: návrh a schéma hotové (`navrhy/DRBG-01 Napajeni.md`, `hardware/kicad-napajeni/`), čeká na ověření na nepájivém poli.
- Tvarovač pulzů z STS-5: návrh a schéma hotové (`navrhy/DRBG-01 Tvarovac.md`, `hardware/kicad-tvarovac/`), čeká na ověření na nepájivém poli (bez trubice, VN zdroj zatím nenavržen).
## Rozhodnutí
- Deska displeje: displej uprostřed, jen jeden konektor J1 1×12 dole, 4× M3 v rozích.
- Na desce displeje nejsou odpory: 8× 100 Ω, BC327 a kondenzátory jsou na hlavní desce.
- Pořadí pinů J1 zvoleno tak, aby se spoje nekřížily (bez propojek).
- Maska jako negativ pro fotocitlivou fólii vytvrzovanou osvitem (měď průhledná, tisk bez zrcadlení).
- Repro na PB6 (TIM4_CH1, PWM), BC337 + R1 1k / R2 10k, napájení z V_SYS, dioda 1N4148, 100 µF + 100 nF. PB7 je využitý pro CHRG (viz napájení).
- Tlačítka přímo na hlavní desce, spínají na GND, interní pull-up, žádné další součástky.
- Napájení: vstup 5–20 V přes modul MP1584 (5 V), TP4056 580 mA, ochrana DW01A + FS8205A, sdílení zátěže přes AO3401A, posuvný vypínač na V_SYS, 3,3 V ze stabilizátoru Blue Pill. PA1 = napětí článku, PB7 = CHRG.
## Známé chyby
- zatím žádné
## Další krok
- Osazení projektu na nepájivé pole
## Nápady
- Využití fotorezistoru pro snímání okolní intenzity osvětlení a na základě měření této veličiny, upravovat jas displeje v reálném čase [ZAMÍTNUTO]
- Pro zdroj 400V použít feritové jádro malého flyback transformátoru, kde primár bude mít 2 x 15 závitů vodičem 0.3mm a sekundár cca. 1000 až 1200 závitů.
- Přidat do projektu sluchátkový výstup. Hlasitost sluchátek se bude nastavovat zvlášť od hlasitosti reproduktoru.
