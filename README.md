# DRBG-01 – ruční měřič gama záření

Vlastní ruční detektor **gama** záření s Geiger-Müllerovou trubicí **STS-5**
a mikrokontrolérem **STM32F103C8T6** (Blue Pill).

- počítá impulzy z GM trubice,
- počítá dávkový příkon (µSv/h) a kumulovanou dávku (µSv),
- zobrazuje na 7segmentovém displeji, klape reproduktorem, loguje přes UART.

## Struktura repozitáře

| Složka | Co obsahuje |
|---|---|
| `STAV.md` | Aktuální stav projektu, rozhodnutí, další krok |
| `navrhy/` | Popisy návrhů jednotlivých bloků (Markdown) + blokové schéma |
| `hardware/` | Schémata a masky DPS v KiCadu 7, každý blok ve vlastní složce |
| `firmware/` | Program pro STM32 v jazyce C (zatím prázdné) |

Katalogové listy součástek (datasheety) nejsou součástí repozitáře, protože jde o cizí
dokumenty. Najdeš je na stránkách výrobců podle označení součástky.
