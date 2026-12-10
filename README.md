
# opgave_selvvalg

## Getting Started

- Press **Ctrl + Shift + B** to build the project.
- Open the Command Palette (**Ctrl + Shift + P**) and search for "MPLAB" to discover other available commands.
- Need more help? Visit the [MPLAB support site](https://www.microchip.com/en-us/support/all) or the [MPLAB website](https://www.microchip.com).
- Found a bug or have feedback? Open the Command Palette (**Ctrl + Shift + P**) and run
  **MPLAB: Report Issue** to let us know.

## Project Structure

- 📦 `_build` — The [CMake build tree](https://cmake.org/cmake/help/latest/manual/cmake.1.html#introduction-to-cmake-buildsystems); safe to delete, regenerated on next build.
- 📦 `cmake` — Generated [CMake](https://cmake.org/) files; can be deleted if `user.cmake` has not been added.
- 🚀 `out` — Final build artifacts.
- ⚙️ `.vscode` — VS Code workspace configuration; see [VS Code docs](https://code.visualstudio.com/docs/getstarted/settings).
- ⚙️ `.vscode\settings.json` — Workspace-specific settings.
- 📝 `.vscode\opgave_selvvalg.mplab.json` — The MPLAB project file. ❗ Should not be deleted.

## Tilslutning på breadboard

Et nummereret diagram med konkrete huller A–J og rækker 1–65 findes i
[`weblearning/opsaetning.html`](weblearning/opsaetning.html). Diagrammet kan også
åbnes direkte som [`weblearning/breadboard.svg`](weblearning/breadboard.svg).

| Del | Signal | ATmega328PB | Bemærkning |
|---|---|---|---|
| DHT22 | DATA | PD6 | Behold eksisterende 10 kΩ pull-up til sensorens forsyning. |
| RX480E | D3 / A | PD2 | Aktiv HIGH. |
| RX480E | D2 / B | PD3 | Aktiv HIGH. |
| RX480E | D1 / C | PD4 | Aktiv HIGH. |
| RX480E | D0 / D | PD5 | Aktiv HIGH. |
| OLED | SDA | PC4 / SDA0 | I²C-datalinje; kontrollér pull-ups på modulet. |
| OLED | SCL | PC5 / SCL0 | I²C-clock; kontrollér pull-ups på modulet. |
| Spiller A | LED 1–5 | PB0–PB4 | Anode til pin, katode gennem egen 330 Ω til GND. |
| Spiller B | LED 1–4 | PC0–PC3 | Anode til pin, katode gennem egen 330 Ω til GND. |
| Spiller B | LED 5 | PD7 | Anode til pin, katode gennem egen 330 Ω til GND. |
| Alle moduler | GND | Fælles GND | MCU, DHT22, RX480E og OLED skal dele stel. |
| Alle moduler | VCC | Efter modulernes mærkning | Se spændingsbeslutningen nedenfor. |

**Beslut før OLED tilsluttes:** Kontrollér det konkrete OLED-moduls tilladte VCC
og I²C-logikspænding. Nogle moduler tåler 5 V og har egne pull-ups; andre er
kun til 3,3 V og kræver niveauomformer ved en 5 V ATmega328PB. Koden antager
adresse `0x3C` og eksterne pull-ups på SDA/SCL. Kontroller også, at RX480E er
sat i *momentary mode*; toggle/latch giver ikke et nyt HIGH for hvert tryk.

## Test én del ad gangen

1. **LED:** Tilslut LED'erne og deres 330 Ω modstande. Brug A/B-knapperne til
   at tænde én LED pr. point. Kontroller polaritet og den enkelte pin, hvis en
   LED ikke lyser.
2. **RX480E:** Tilslut modtagerens VCC, GND og D0–D3. Sæt den i momentary mode.
   Hold øje med `seneste_knap` i Watch: A, B, C og D skal kun registreres én
   gang pr. tryk. Se også `rx433_read()` eller `PIND` for rå HIGH-signaler.
3. **OLED:** Kontrollér modulets spænding og pull-ups, og tilslut SDA/SCL.
   `oled_status` skal blive 1 i Watch, og displayet skal vise den gemte stilling
   under `SPILLER 1` og `SPILLER 2` eller den gemte vinder. Hvis status er 0,
   kontrollér først VCC, GND og adresse 0x3C.
4. **Samlet:** Tilslut DHT22 som før. Efter lidt over 2 sekunder skal `status`
   være 0, og temperatur/fugt skal vises både i Watch og på OLED. Tryk A–D
   mens programmet kører, og kontrollér pointene på OLED og LED-rækkerne.

## Scoreboard

| Knap | Funktion |
|---|---|
| A | Spiller A får ét point. |
| B | Spiller B får ét point. |
| C | Ét tryk trækker ét point fra spiller A efter cirka 0,6 sekund. To hurtige C-tryk nulstiller spillet. |
| D | Ét tryk trækker ét point fra spiller B efter cirka 0,6 sekund. To hurtige D-tryk nulstiller spillet. |

Ved fem point stoppes pointgivningen. Vinderens LED'er blinker, og OLED viser
vinderen med det samme. Tryk C eller D to gange inden for 0,6 sekund efter
første slip for at starte et nyt spil. Temperatur og
luftfugtighed vises centreret på nederste linje, også når
vinderskærmen vises. Sidste knap kan ses som `seneste_knap` i Watch.

## Point i EEPROM

Stillingen gemmes automatisk, når der lægges et point til, trækkes et point fra
eller nulstilles. Begge spilleres point ligger i én EEPROM-byte: A i de øverste
fire bits og B i de nederste. Stillingen 3–2 gemmes som `0x32`.

Ved opstart gendannes point, LED'er og en eventuel vinder. Tomme eller ugyldige
data giver et nyt spil på 0–0. Dobbelttryk på C eller D gemmer også nulstillingen.
`eeprom_update_byte()` skriver kun, når den gemte byte skal ændres; der gemmes
ikke ved LED-blink eller sensormålinger.

**Test på boardet:** Programmér én gang, vælg fx 3–2, tag USB-strømmen fra og
tænd igen uden genprogrammering. Stillingen skal fortsat være 3–2. Gentag efter
et minuspoint, ved fem point og efter nulstilling. Genprogrammering kan overskrive
EEPROM; testen gælder almindelig sluk og tænd.

Timer1 er fortsat reserveret til DHT22. Timer2 tæller cirka 10 ms pr. trin,
så hovedløkken kan afsøge RX480E uden en lang ventefunktion. I²C-visning og
DHT22-aflæsning er stadig korte blokerende perioder; meget korte radiosignaler
kan derfor ikke garanteres opfanget med polling. Elektriske niveauer,
OLED-adresse, LED-polaritet og faktiske målinger skal bekræftes på breadboardet.
