# ForEarth

A tiny monochrome wave-based side shooter for Arduino Nano/Uno and a 128×64 SSD1306 OLED.

![ForEarth start screen](assets/splash.gif)

Part of **Gearback** — a small collection of self-contained Arduino/OLED games built around the same compact three-button setup.

This is an original hobby project and is not affiliated with any third-party game or brand.

## Highlights

- Wave-based shooter with vertical movement
- Multiple enemy types, including dodgers and heavy enemies
- Heavy laser mechanic and collectible power-ups
- Automatic firing based on the active fire mode
- EEPROM-backed high score
- Start, menu, standby, and wake flows
- Designed for ATmega328P-class boards

## Hardware

- Arduino Nano or Uno (ATmega328P)
- 128×64 SSD1306 OLED over I2C, default address `0x3C`
- Three momentary buttons

### Libraries

- Adafruit GFX Library
- Adafruit SSD1306
- Wire (bundled with Arduino)
- EEPROM (bundled on AVR)

## Wiring

| Function | Pin |
| --- | --- |
| OLED SDA | A4 |
| OLED SCL | A5 |
| OLED VCC | 5V |
| OLED GND | GND |
| Move up | D6 |
| Move down | D7 |
| Menu / sleep | D3 |

Buttons use the MCU's internal pull-ups and are active-low.

## Build and upload

1. Open `ForEarth.ino` in Arduino IDE or build it with Arduino CLI.
2. Select an Arduino Nano or Uno with an ATmega328P.
3. Install the required Adafruit libraries.
4. Select the correct serial port and upload.

Some Nano clones may require the **Old Bootloader** processor option.

## Controls

- Hold D6: move up
- Hold D7: move down
- D3 short press: standby / wake
- D3 long press: open or exit the menu
- Use D6/D7 to navigate the menu and short-press D3 to select

Firing is automatic according to the current power-up; collect power-ups to change fire mode.

## Repository layout

- `ForEarth.ino` — complete game sketch
- `assets/` — source/reference artwork for the game presentation

The runtime graphics are embedded directly in the sketch.

## License

MIT — see `LICENSE`.
