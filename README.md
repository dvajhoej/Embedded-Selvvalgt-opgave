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

| Del          | Signal  | ATmega328PB               | Bemærkning                                                 |
| ------------ | ------- | ------------------------- | ---------------------------------------------------------- |
| DHT22        | DATA    | PD6                       | Behold eksisterende 10 kΩ pull-up til sensorens forsyning. |
| RX480E       | D3 / A  | PD2                       | Aktiv HIGH.                                                |
| RX480E       | D2 / B  | PD3                       | Aktiv HIGH.                                                |
| RX480E       | D1 / C  | PD4                       | Aktiv HIGH.                                                |
| RX480E       | D0 / D  | PD5                       | Aktiv HIGH.                                                |
| OLED         | SDA     | PC4 / SDA0                | I²C-datalinje; kontrollér pull-ups på modulet.             |
| OLED         | SCL     | PC5 / SCL0                | I²C-clock; kontrollér pull-ups på modulet.                 |
| Spiller A    | LED 1–5 | PB0–PB4                   | Anode til pin, katode gennem egen 330 Ω til GND.           |
| Spiller B    | LED 1–4 | PC0–PC3                   | Anode til pin, katode gennem egen 330 Ω til GND.           |
| Spiller B    | LED 5   | PD7                       | Anode til pin, katode gennem egen 330 Ω til GND.           |
| Alle moduler | GND     | Fælles GND                | MCU, DHT22, RX480E og OLED skal dele stel.                 |
| Alle moduler | VCC     | Efter modulernes mærkning | Se spændingsbeslutningen nedenfor.                         |

## Scoreboard

| Knap | Funktion                                                                                             |
| ---- | ---------------------------------------------------------------------------------------------------- |
| A    | Spiller A får ét point.                                                                              |
| B    | Spiller B får ét point.                                                                              |
| C    | Ét tryk trækker ét point fra spiller A efter cirka 0,6 sekund. To hurtige C-tryk nulstiller spillet. |
| D    | Ét tryk trækker ét point fra spiller B efter cirka 0,6 sekund. To hurtige D-tryk nulstiller spillet. |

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
