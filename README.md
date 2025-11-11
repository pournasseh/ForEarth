# ForEarth (Arduino Game)

A wave-based vertical movement shooter for Arduino Nano/Uno with a 128x64 I2C SSD1306 OLED. Features waves with varied enemy behaviors (base, dodger, heavy), a heavy laser mechanic, simple background lines, power-ups, sleep/wake, and an in-game menu.

This is an original hobby project; not affiliated with any third-party brand. Recommended board: “Arduino Nano Super Mini” (ATmega328P).

## Requirements
- Arduino IDE or Arduino CLI
- Target board: Arduino Nano/Uno (ATmega328P)
- 128x64 SSD1306 OLED via I2C (default address 0x3C)
- Libraries:
  - Adafruit GFX Library
  - Adafruit SSD1306
  - Wire (bundled)
  - EEPROM (bundled on AVR)

Install libraries from Arduino IDE:
- Sketch → Include Library → Manage Libraries
- Search and install “Adafruit GFX Library” and “Adafruit SSD1306”

## Wiring (Nano/Uno)
- SSD1306 OLED (I2C):
  - SDA → A4
  - SCL → A5
  - VCC → 5V
  - GND → GND
- Buttons (internal pull-ups, active-LOW):
  - `UP_BTN` on D6 (move up)
  - `DOWN_BTN` on D7 (move down)
  - `SLEEP_BTN` on D3 (short = sleep/wake, long = open/exit menu)

Note: For other boards, adjust I2C pins accordingly.

## Repo Layout
- `project.ino`: main game sketch
- `src/`: assets (e.g., a splash image; not directly used by the sketch)

## Build & Upload
1) Open `project.ino` in Arduino IDE.
2) Tools:
   - Board: Arduino Nano (or Uno)
   - Processor: ATmega328P (Old Bootloader if your Nano clone needs it)
   - Port: select the correct COM port
3) Ensure required libraries are installed.
4) Click Upload.

Notes:
- I2C address is `0x3C`; if your display differs, change it in `display.begin(...)`.
- High score is stored in EEPROM.
- Arduino IDE may prompt to rename the folder to match `project.ino`. You can accept or keep your folder and open the file directly.

## Controls
- D6 (hold): move up
- D7 (hold): move down
- D3 short-press: sleep; press again to wake
- D3 long-press: open menu (navigate with D6/D7; short-press D3 to select/exit)
- Firing is automatic based on the current power-up; collect power-ups to change fire mode


## License
MIT — see `LICENSE`.


