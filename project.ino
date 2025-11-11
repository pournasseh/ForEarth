// =====================
//  Spaceship v10 — Patch: slower BG + Heavy 8-way radial + single Heavy
//  Extra life spec: 3 lives total; Game Over on 4th explosion (no extra respawn)
//  Score centered under GAME OVER (no "Score: " label)
// =====================

#define BG_ZIGZAG 1  // keep BG ON

#include <Adafruit_GFX.h>
#include <avr/pgmspace.h>
#include <stdint.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

static bool gNewHighGameOver = false;
#include <avr/sleep.h>
#include <avr/power.h>
#include <EEPROM.h>
#include <string.h>

// === Prototypes (early) ===
void playerTakeHit();
void drawHeavyLaser();
// === End prototypes ===


extern Adafruit_SSD1306 display;
// ---- UI text in PROGMEM to save RAM ----
// --- Minimal center-print that takes F() literal and char count (no RAM, no PROGMEM ptr math) ---
const char MENU_ABOUT[] PROGMEM = "About";
const char MENU_RESET[] PROGMEM = "Reset High Score";
const char MENU_EXIT[] PROGMEM = "Exit";
const char *const MENU_ITEMS[] PROGMEM = { MENU_ABOUT, MENU_RESET, MENU_EXIT };

const char ABOUT_TITLE[] PROGMEM = "About";
#ifndef HEAVY_MAX_HP
#define HEAVY_MAX_HP 10
#endif

// ---- EEPROM layout for high score ----
// [0..1]: signature (uint16), [2..5]: highscore (uint32, little-endian)
#define EE_SIG_ADDR 0
#define EE_HS_ADDR 2
#define EE_SIG_VAL 0x51C0  // 16-bit signature 'Q\xC0' (any non-zero marker)
void startPlayerEntry();


// ---- Frame-timer helpers (16ms/frame) ----
#define FRAME_MS 16
#define FRAME_NEVER 0xFFFF
static inline uint16_t ms2f(uint32_t ms) {
  return (uint16_t)((ms + (FRAME_MS / 2)) / FRAME_MS);
}
static inline bool due16(uint16_t due, uint16_t now16) {
  return (int16_t)(now16 - due) >= 0;
}
static uint16_t frame16 = 0;  // increments once per game loop
#define ORB_ACTIVE 0x01
#define ORB_ENTERED 0x02
#define ORB_SHOT 0x04

// ---- Intro background bitmap ----
static const unsigned char PROGMEM INTRO_BG[] = {
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x03,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xC0,
  0x07,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xE0,
  0x01,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x60,
  0x1C,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x60,
  0x16,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x60,
  0x1B,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xE0,
  0x1C,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xC0,
  0x0F,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x03,
  0x00,
  0x00,
  0x03,
  0x00,
  0x00,
  0x00,
  0x00,
  0x90,
  0x64,
  0x00,
  0x00,
  0x00,
  0x80,
  0x08,
  0x00,
  0x00,
  0x00,
  0xE0,
  0x2F,
  0x00,
  0x00,
  0x00,
  0x00,
  0x98,
  0x64,
  0x52,
  0xBB,
  0x11,
  0xB1,
  0x2B,
  0x00,
  0x00,
  0x00,
  0xF8,
  0x6F,
  0x00,
  0x00,
  0x00,
  0x00,
  0xB0,
  0x24,
  0x55,
  0xA9,
  0x21,
  0xBA,
  0x42,
  0x00,
  0x00,
  0x00,
  0xF8,
  0xCF,
  0x00,
  0x00,
  0x00,
  0x00,
  0x28,
  0x25,
  0x72,
  0xA9,
  0xBB,
  0xB3,
  0x72,
  0x00,
  0x00,
  0x00,
  0x74,
  0x9C,
  0x01,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x72,
  0x7E,
  0x01,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x3A,
  0x67,
  0xFB,
  0xE3,
  0x87,
  0x1F,
  0xC0,
  0x1F,
  0x0C,
  0xFC,
  0xF8,
  0xE7,
  0x3C,
  0x00,
  0x00,
  0x00,
  0xB1,
  0xC3,
  0xFE,
  0xFB,
  0x8F,
  0x7F,
  0xC0,
  0x1F,
  0x1C,
  0xFC,
  0xFB,
  0xEF,
  0x3C,
  0x00,
  0x00,
  0x00,
  0x81,
  0x99,
  0xFD,
  0xF9,
  0x9F,
  0x7F,
  0xC0,
  0x1F,
  0x1E,
  0xFC,
  0xFB,
  0xE7,
  0x38,
  0x00,
  0x00,
  0x80,
  0x98,
  0xA5,
  0x3D,
  0x3C,
  0x9E,
  0x73,
  0xC0,
  0x01,
  0x3E,
  0x9C,
  0xC3,
  0xF1,
  0x3C,
  0x7E,
  0x00,
  0x80,
  0xB0,
  0x81,
  0xFD,
  0x1D,
  0xBC,
  0x7F,
  0xC0,
  0x0F,
  0x3F,
  0xFC,
  0xC3,
  0xF1,
  0x3F,
  0x7D,
  0x00,
  0x00,
  0x01,
  0x83,
  0xFE,
  0x1D,
  0xBC,
  0x7F,
  0xC0,
  0x0F,
  0x7F,
  0xFC,
  0xC3,
  0xF1,
  0xBF,
  0xC9,
  0x01,
  0x00,
  0x01,
  0x66,
  0xFC,
  0x3D,
  0xBC,
  0x3F,
  0xC0,
  0x8F,
  0x73,
  0xFC,
  0xC1,
  0xF1,
  0x7F,
  0xDE,
  0x01,
  0x00,
  0x02,
  0x3C,
  0x3C,
  0x7C,
  0xBE,
  0x3F,
  0xC0,
  0x81,
  0xFF,
  0xFC,
  0xC1,
  0xF1,
  0x3C,
  0xB1,
  0x03,
  0x00,
  0x02,
  0x00,
  0x39,
  0xF8,
  0x97,
  0x7B,
  0xC0,
  0xDF,
  0xFF,
  0xDC,
  0xC3,
  0xF1,
  0xBC,
  0x24,
  0x03,
  0x00,
  0x04,
  0x80,
  0x3C,
  0xF0,
  0xB5,
  0xF3,
  0xC0,
  0xFF,
  0xFB,
  0x9D,
  0xE7,
  0xF1,
  0x3C,
  0x64,
  0x02,
  0x00,
  0x08,
  0x40,
  0x1C,
  0xE0,
  0xA8,
  0xF3,
  0x60,
  0x80,
  0xC1,
  0x9D,
  0xC7,
  0x61,
  0xB8,
  0x20,
  0x01,
  0x00,
  0x10,
  0x30,
  0x00,
  0x80,
  0xD0,
  0x00,
  0xF8,
  0xFF,
  0x1F,
  0x00,
  0x00,
  0x00,
  0x40,
  0x13,
  0x02,
  0x00,
  0xC0,
  0x0C,
  0x00,
  0x80,
  0x80,
  0x0F,
  0xFE,
  0xFE,
  0xFF,
  0x01,
  0x00,
  0x00,
  0x40,
  0x4A,
  0x02,
  0x00,
  0x00,
  0x03,
  0x00,
  0x00,
  0x01,
  0xFC,
  0x7F,
  0x04,
  0x78,
  0x00,
  0x00,
  0x00,
  0x80,
  0x00,
  0x01,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x81,
  0x7D,
  0x01,
  0x81,
  0x07,
  0x00,
  0x00,
  0x00,
  0x00,
  0xA1,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xC0,
  0x31,
  0x00,
  0xC0,
  0x60,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x34,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x08,
  0x00,
  0x1C,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x03,
  0xFC,
  0x03,
  0x03,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xF8,
  0x03,
  0x00,
  0xC2,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0xFE,
  0xFF,
  0x01,
  0x30,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x86,
  0x0F,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x78,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
};


// 8-direction unit-ish vectors for radial bursts (in PROGMEM to save RAM)
static const int8_t PROGMEM DIR8[8][2] = {
  { -3, 0 }, { -2, -2 }, { 0, -3 }, { +2, -2 }, { +3, 0 }, { +2, +2 }, { 0, +3 }, { -2, +2 }
};

// Compact helper: reuse DIR8 for 8-way radial burst (saves flash vs duplicated loops)

// Fwd decls for enemy bullet spawner (used by spawnRadial8_DIR)
void spawnEnemyBullet(int x, int y);
void spawnEnemyBullet(int x, int y, int vx, int vy);
static void spawnRadial8_DIR(int x, int y) {
  for (int k = 0; k < 8; k++) {
    int8_t vx = (int8_t)pgm_read_byte(&DIR8[k][0]);
    int8_t vy = (int8_t)pgm_read_byte(&DIR8[k][1]);
    spawnEnemyBullet(x, y, vx, vy);
  }
}

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ===== XBM LSB-first renderer without large RAM buffer =====
void drawXbmLSB(int x, int y, const uint8_t *xbm, int w, int h, uint16_t color) {
  int rowBytes = (w + 7) / 8;
  for (int yy = 0; yy < h; yy++) {
    for (int bx = 0; bx < rowBytes; bx++) {
      uint8_t b = pgm_read_byte(&xbm[yy * rowBytes + bx]);
      for (int bit = 0; bit < 8; bit++) {
        int xx = bx * 8 + bit;
        if (xx >= w) break;
        if (b & (1 << bit)) {
          display.drawPixel(x + xx, y + yy, color);
        }
      }
    }
  }
}
// =======================================================================

// ---------------- Pins ----------------
#define UP_BTN 6
#define DOWN_BTN 7
#define SLEEP_BTN 3

// ---- Menu state / long-press D3 ----

// --- Button state flags to save RAM ---
static uint8_t gBtnFlags = 0;
#define F_D3_WAS_DOWN 0x01
#define F_D3_LONG 0x02
#define F_D3_PREV 0x04
#define F_D3_INMENU 0x08
#define F_UP_PREV 0x10
#define F_DN_PREV 0x20
static uint8_t menuIndex = 0;  // 0: About, 1: Reset High Score, 2: Exit
static unsigned long d3PressStart = 0;
static unsigned long lastBtnEdgeMs = 0;
const unsigned long BTN_EDGE_DB = 60;

static inline bool upEdge() {
  unsigned long now = millis();
  if (now - lastBtnEdgeMs < BTN_EDGE_DB) return false;
  bool cur = digitalRead(UP_BTN);
  bool prev = (gBtnFlags & F_UP_PREV) ? LOW : HIGH;
  bool fired = (prev == HIGH && cur == LOW);
  if (cur == LOW) gBtnFlags |= F_UP_PREV;
  else gBtnFlags &= ~F_UP_PREV;
  if (fired) lastBtnEdgeMs = now;
  return fired;
}
static inline bool downEdge() {
  unsigned long now = millis();
  if (now - lastBtnEdgeMs < BTN_EDGE_DB) return false;
  bool cur = digitalRead(DOWN_BTN);
  bool prev = (gBtnFlags & F_DN_PREV) ? LOW : HIGH;
  bool fired = (prev == HIGH && cur == LOW);
  if (cur == LOW) gBtnFlags |= F_DN_PREV;
  else gBtnFlags &= ~F_DN_PREV;
  if (fired) lastBtnEdgeMs = now;
  return fired;
}

// ===== Intro State Machine (no blocking) =====
enum AppScreen { SCREEN_START,
                 SCREEN_GAME,
                 SCREEN_MENU,
                 SCREEN_ABOUT };
AppScreen currentScreen = SCREEN_START;

unsigned long lastBlink = 0;
bool showPrompt = true;
const unsigned long BLINK_MS = 450;

unsigned long lastReadMs = 0;
const unsigned long DEBOUNCE_MS = 25;
bool keyHeld = false;

bool anyKeyDownRaw() {
  return (digitalRead(UP_BTN) == LOW) || (digitalRead(DOWN_BTN) == LOW);
}

bool anyKeyPressedEdge() {
  unsigned long now = millis();
  if (now - lastReadMs < DEBOUNCE_MS) return false;
  lastReadMs = now;
  bool down = anyKeyDownRaw();
  bool pressed = (down && !keyHeld);
  keyHeld = down;
  return pressed;
}

void resetGame();
// ---------------- Player ----------------
int planeX = 10;
int planeY = SCREEN_HEIGHT / 2;

// ---------------- Bullets (player) ----------------
#define MAX_BULLETS 6
int bulletX[MAX_BULLETS];
int8_t bulletY[MAX_BULLETS];
bool bulletActive[MAX_BULLETS];
int8_t bulletVy[MAX_BULLETS];
unsigned long lastBulletTime = 0;
const unsigned long bulletInterval = 500;  // 0.5s
const int bulletSpeed = 8;

// ---------------- Enemy Bullets (vx, vy) ----------------
struct EnemyBullet {
  int x, y;
  int8_t vx, vy;
  bool active;
};
#define MAX_EBUL 18
EnemyBullet ebul[MAX_EBUL];

// ---------------- Sleep ----------------
bool isSleeping = false;

// ---------------- Simple BG (optional) ----------------
#if BG_ZIGZAG
struct SlantedLine {
  bool active;
  int x, y;
  int8_t dx, dy, amp, speed;
} bg;
// PATCH: bg.speed = 1 (slower than base vx=2)
void spawnBG() {
  bg.active = true;
  bg.x = SCREEN_WIDTH + 10;
  bg.y = -10;
  bg.dx = 16;
  bg.dy = 10;
  bg.amp = 4;
  bg.speed = 1;
}
void updateBG() {
  if (!bg.active) return;
  bg.x -= bg.speed;
  if (bg.x + 6 * bg.dx < 0) bg.active = false;
}
void drawBG() {
  if (!bg.active) return;
  int px = bg.x + bg.amp, py = bg.y;
  int bx = bg.x, by = bg.y;
  for (int i = 0; i < 10; i++) {
    bx += bg.dx;
    by += bg.dy;
    int tx = (i & 1) ? (bx + bg.amp) : (bx - bg.amp);
    int ty = by;
    display.drawLine(px, py, tx, ty, SSD1306_WHITE);
    px = tx;
    py = ty;
    if (by > SCREEN_HEIGHT + 12 || by < -12) break;
  }
}
#endif

// ---------------- Enemies ----------------
#define TYPE_BASE 0
#define TYPE_DODGER 1
#define TYPE_HEAVY 2
#define TYPE_GRENADE 4

struct Orb {
  int x, y;        // coords
  int spawnX;      // spawn
  int explodeX;    // grenade
  uint8_t r;       // radius
  int8_t vx, vy;   // speeds
  uint8_t type;    // TYPE_*
  uint8_t health;  // hp
  // Heavy patrol box
  uint8_t minX, maxX;
  uint8_t minY, maxY;
  // Timers
  uint16_t nextShotDue;
  uint16_t nextBurstDue;
  // Flags
  uint8_t flags;  // ORB_ACTIVE / ORB_ENTERED / ORB_SHOT
};

const int MAX_ORBS = 5;
Orb orbs[MAX_ORBS];

// ---- Heavy Laser state (global) ----
struct HeavyLaserState {
  uint8_t active;             // 0=off, 1=charge, 2=beam
  uint8_t idx;                // orbs[] index (255 none)
  uint16_t start;             // frame16 at phase start
  int8_t vy_backup;           // restore after beam
  int8_t vx_backup;           // restore after beam
  uint8_t shots_until_laser;  // bullets to fire before next laser
};
static HeavyLaserState heavyLaser = { 0, 255, 0, 0, 0, 5 };

// ---- Powerup assets & state (ported from 39-2) ----
const int8_t SIN16_2PX[16] PROGMEM = { 0, 1, 2, 2, 1, 0, -1, -2, -2, -1, 0, 1, 2, 2, 1, 0 };
const int8_t SIN32_30[32] PROGMEM = { 0, 6, 11, 17, 21, 25, 28, 29, 30, 29, 28, 25, 21, 17, 11, 6, 0, -6, -11, -17, -21, -25, -28, -29, -30, -29, -28, -25, -21, -17, -11, -6 };
const uint16_t PU_BMP[3][10] PROGMEM = {
  // 0: NORMAL
  {
    0b0111111110,
    0b1100000011,
    0b1000000001,
    0b1000000001,
    0b1000110001,
    0b1000110001,
    0b1000000001,
    0b1000000001,
    0b1100000011,
    0b0111111110 },
  // 1: FAST
  {
    0b0111111110,
    0b1100000011,
    0b1000000001,
    0b1000000001,
    0b1011001101,
    0b1011001101,
    0b1000000001,
    0b1000000001,
    0b1100000011,
    0b0111111110 },
  // 2: TRIPLE
  {
    0b0111111110,
    0b1100000011,
    0b1000011001,
    0b1000011001,
    0b1011000001,
    0b1011000001,
    0b1000011001,
    0b1000011001,
    0b1100000011,
    0b0111111110 }
};
// ---- Powerup (tiny) ----
enum { PU_NORMAL = 0,
       PU_FAST = 1,
       PU_TRIPLE = 2 };
struct Powerup {
  int8_t x, y, vx, vy;
  uint8_t type;
  bool active;
  uint8_t phase;
};
static Powerup pu[2] = { { 0, 0, -1, 0, 0, false, 0 }, { 0, 0, -1, 0, 0, false, 0 } };
static uint8_t gShootMode = PU_NORMAL;  // current player fire mode

static inline void spawnPlayerShots(int x, int y);
static inline void maybeSpawnPowerupAt(int x, int y);
static inline void drawPowerupIcon(int x, int y, uint8_t type);





// ==== Heavy Laser control (imported from 39-2) ====
static inline void startHeavyLaser(uint8_t idx) {
  if (heavyLaser.active) return;
  heavyLaser.active = 1;
  heavyLaser.idx = idx;
  heavyLaser.start = frame16;

  Orb &h = orbs[idx];
  heavyLaser.vy_backup = h.vy;
  heavyLaser.vx_backup = h.vx;
  h.vx = 0;  // freeze X while lasering (no X motion)
  // During laser: move only on Y in a single direction, constant speed (±1)
  h.vy = (planeY >= h.y) ? 1 : -1;
}
static inline void clearPowerups() {
  for (int k = 0; k < 2; k++) { pu[k].active = false; }
}


void updateHeavyLaser_Hit() {
  if (!heavyLaser.active || heavyLaser.idx == 255) return;
  const uint16_t CHARGE = ms2f(250);  // shortened charge
  const uint16_t BEAM = ms2f(500);    // shortened beam
  const Orb &owner = orbs[heavyLaser.idx];
  // Abort if owner gone or died
  if (!(owner.flags & ORB_ACTIVE) || owner.type != TYPE_HEAVY || owner.health == 0) {
    if ((owner.flags & ORB_ACTIVE) && owner.type == TYPE_HEAVY) {
      orbs[heavyLaser.idx].vy = heavyLaser.vy_backup;
      orbs[heavyLaser.idx].vx = heavyLaser.vx_backup;
    }
    heavyLaser.active = 0;
    heavyLaser.idx = 255;
    heavyLaser.shots_until_laser = 5;
    return;
  }

  uint16_t t = frame16 - heavyLaser.start;

  // charge  beam
  if (heavyLaser.active == 1) {
    if (t >= CHARGE) {
      heavyLaser.active = 2;
      heavyLaser.start = frame16;
      t = 0;
    } else return;
  }

  // beam phase
  if (heavyLaser.active == 2) {
    if (t >= BEAM) {
      Orb &h = orbs[heavyLaser.idx];
      h.vy = heavyLaser.vy_backup;
      h.vx = heavyLaser.vx_backup;
      heavyLaser.active = 0;
      heavyLaser.idx = 255;
      heavyLaser.shots_until_laser = (uint8_t)random(5, 11);  // 5..10 bullets before next laser
      return;
    }
    uint16_t half = BEAM / 2;
    uint8_t thick = (t <= half) ? (uint8_t)(1 + (4 * t) / (half ? half : 1))
                                : (uint8_t)(1 + (4 * (BEAM - t)) / (half ? half : 1));
    if (thick < 1) thick = 1;
    if (thick > 5) thick = 5;

    const Orb &h = orbs[heavyLaser.idx];
    int x0 = h.x - h.r;  // left edge of heavy
    int y = h.y;

    // Player hit test for LEFT-going beam
    if (planeX <= x0) {
      int dy = planeY - y;
      if (dy < 0) dy = -dy;
      if (dy <= (thick >> 1) + 3) { playerTakeHit(); }
    }
  }
}

void drawHeavyLaser() {
  static uint8_t last_drawn = 0;
  static int last_x0 = 0, last_y = 0, last_r = 0;
  // If inactive, erase any leftover charge ring and exit
  if (!heavyLaser.active || heavyLaser.idx == 255) {
    if (last_drawn) {
      for (int rr = 0; rr <= last_r; rr++) display.drawCircle(last_x0, last_y, rr, SSD1306_BLACK);
      last_drawn = 0;
    }
    return;
  }
  const uint16_t CHARGE = ms2f(250);
  const uint16_t BEAM = ms2f(500);
  uint16_t t = frame16 - heavyLaser.start;
  const Orb &h = orbs[heavyLaser.idx];
  int x0 = h.x - h.r;
  int y = h.y;
  // Fallback: promote to BEAM if charge time has elapsed
  if (heavyLaser.active == 1 && t >= CHARGE) {
    heavyLaser.active = 2;
    heavyLaser.start = frame16;
    t = 0;
  }
  if (heavyLaser.active == 1) {
    uint8_t r = 1 + (uint8_t)((t * 2) / (CHARGE ? CHARGE : 1));
    if (r > 3) r = 3;
    display.drawCircle(x0, y, r, SSD1306_WHITE);
    display.drawPixel(x0, y, SSD1306_WHITE);
    last_drawn = 1;
    last_x0 = x0;
    last_y = y;
    last_r = r;
    return;
  }
  if (t >= BEAM) return;
  uint16_t half = BEAM / 2;
  uint8_t thick = (t <= half) ? (uint8_t)(1 + (4 * t) / (half ? half : 1))
                              : (uint8_t)(1 + (4 * (BEAM - t)) / (half ? half : 1));
  if (thick < 1) thick = 1;
  if (thick > 5) thick = 5;
  int x1 = 0;
  int top = y - (thick >> 1);
  for (int yy = 0; yy < thick; yy++) {
    int yline = top + yy;
    if (yline >= 0 && yline < (int)display.height()) {
      display.drawFastHLine(x1, yline, x0 - x1 + 1, SSD1306_WHITE);
    }
  }
  display.drawCircle(x0, y, thick, SSD1306_WHITE);
  display.drawPixel(x0, y, SSD1306_WHITE);
}


unsigned long lastOrbSpawn = 0;
const unsigned long minOrbGapMs = 800;
unsigned long lastDodgerSpawn = 0;
unsigned long lastHeavySpawn = 0;

// ---------------- Effects ----------------
struct Explosion {
  int8_t x, y;
  uint8_t t, dr, life, delay2;
  bool active;
};
#define MAX_EXPL 4
Explosion expl[MAX_EXPL];

struct HitSpark {
  int8_t x, y;
  uint8_t len;
  bool active;
};
#define MAX_HITS 4
// DEBUG_SEQUENTIAL removed (always using spawnEnemiesSequenced)
// 1 = on, 0 = off

const uint8_t SEQ_ORDER[] = { TYPE_BASE, TYPE_DODGER, TYPE_HEAVY };
uint8_t seqIndex = 0;
unsigned long lastSeqSpawn = 0;
const unsigned long seqGapMs = 800;  // gap between spawns (ms)

HitSpark hits[MAX_HITS];

// ---------------- Score / Lives ----------------
unsigned long score = 0;
// ---- Wave Banner / Spawn Hold ----
bool spawnHold = false;                 // when true, spawner is paused
bool waveBannerActive = false;          // draw "WAVE N" overlay
unsigned long waveBannerUntil = 0;      // banner end time
uint8_t waveBannerNum = 1;              // which wave number to show
bool scheduleEntryOnBannerEnd = false;  // only for first wave
bool forceWaveReset = false;

// Global tracker for current wave (used for Basic-B death burst)
volatile uint8_t gWave = 1;

// New timing for inter-wave banner holds
unsigned long waveBannerStartAt = 0;    // when to start the next wave banner (after pre-silence)
unsigned long postBannerHoldUntil = 0;  // hold spawns for 0.75s after banner ends
                                        // request spawner to reset its statics


unsigned long highScore = 0;  // simple RAM-only high score
int lives = 3;                // 3 lives; Game Over on the 4th explosion
bool playerInv = false;
bool playerVisible = true;
int playerBlinkCount = 0;
unsigned long playerNextBlink = 0;
int playerHits = 0;
bool gameOver = false;
bool playerExploding = false;
bool playerEntering = false;
unsigned long playerEnterStart = 0;
int targetPlaneX = 0;
const unsigned long enterDuration = 1000;
unsigned long playerExplodeUntil = 0;

// ---------------- Prototypes ----------------

static inline bool anyOrbActive() {
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) return true;
  return false;
}
static inline int firstActiveOrb() {
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) return i;
  return -1;
}
void spawnOrb();

void spawnByType(uint8_t t) {
  int idx = findFreeOrb();
  if (idx < 0) return;
  Orb &o = orbs[idx];
  unsigned long now = millis();

  if (t == TYPE_BASE) {
    o.type = TYPE_BASE;
    o.r = 5;
    o.vx = 2;
    o.vy = 0;
    o.y = random(8, SCREEN_HEIGHT - 8);
    o.spawnX = SCREEN_WIDTH + random(10, 30);
    o.x = o.spawnX;
    o.health = 2;
    o.flags = 0;

    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
  } else if (t == TYPE_DODGER) {
    o.type = TYPE_DODGER;
    o.r = 4;
    o.vx = 3;
    o.vy = (random(0, 2) == 0) ? +1 : -1;
    o.y = random(10, SCREEN_HEIGHT - 10);
    o.spawnX = SCREEN_WIDTH + random(6, 24);
    o.x = o.spawnX;
    o.health = 1;
    o.flags = 0;

    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
  } else {  // TYPE_HEAVY
    o.type = TYPE_HEAVY;
    o.r = 9;
    o.vx = 2;
    o.vy = 1;
    o.y = random(12, SCREEN_HEIGHT - 12);
    o.spawnX = SCREEN_WIDTH + random(10, 24);
    o.x = o.spawnX;
    o.health = 10;
    o.flags = 0;
    // Delay FIRST laser on spawn for this Heavy
    heavyLaser.shots_until_laser = (uint8_t)(heavyLaser.shots_until_laser + 4);
    int targetX = SCREEN_WIDTH - (SCREEN_WIDTH / 3);
    o.minX = targetX - 6;
    if (o.minX < SCREEN_WIDTH / 2) o.minX = SCREEN_WIDTH / 2;
    o.maxX = targetX + 6;
    if (o.maxX > SCREEN_WIDTH - o.r - 2) o.maxX = SCREEN_WIDTH - o.r - 2;
    o.minY = o.r + 1;
    o.maxY = SCREEN_HEIGHT - o.r - 1;
    o.nextShotDue = frame16 + ms2f(300);
    o.nextBurstDue = frame16 + ms2f(86400000UL);  // disabled periodic burst
    o.flags |= ORB_SHOT;
    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
  }
}
// -------- Centralized sequenced spawner (Basic -> Dodger -> Heavy) --------
void spawnEnemiesSequenced() {
  // Wave/Set scheduler with event-gated inter-set spacing and ordered lanes
  // - Within a Set:

  //   TYPE_DODGER (D): gap = 2 × gapBaseD
  // - Between Sets:




  static uint8_t wave = 1;
  static bool waveInit = false;
  static bool waitingHeavyDeath = false;
  static unsigned long nextDue = 0;
  static unsigned long restUntil = 0;

  static uint8_t setsBeforeHeavy = 0;
  static uint8_t setIndex = 0;

  static uint8_t membersLeft = 0;
  static uint8_t membersTotal = 0;
  static uint8_t spawnIndex = 0;
  static uint8_t currentSetType = TYPE_BASE;
  // Permutation params for lane order (no arrays → minimal SRAM)
  static uint8_t laneN = 0;             // positions (= membersTotal) capped at 6
  static uint8_t permA = 1, permB = 0;  // k' = (permA*k + permB) % laneN; gcd(permA, laneN) = 1


  // Event gate between sets
  static bool waitingBetweenSets = false;
  static int gateOrbIndex = -1;  // index of the last-spawned orb of previous set

  // Base gaps per type (base unit before multiplier)
  const unsigned long gapBaseB = 250;  // for TYPE_BASE
  const unsigned long gapBaseD = 300;  // for TYPE_DODGER

  // Heavy HP grows +1 per wave
  static int heavyHP = 10;

  // update global current wave tracker
  gWave = wave;

  unsigned long now = millis();
  if ((long)(now - nextDue) < 0) return;
  // Early exits (after statics are declared)
  if (spawnHold) {
    nextDue = millis() + 10;
    return;
  }
  if (forceWaveReset) {
    wave = 1;
    waveInit = false;
    waitingHeavyDeath = false;
    nextDue = 0;
    restUntil = 0;
    setsBeforeHeavy = 0;
    setIndex = 0;
    membersLeft = 0;
    membersTotal = 0;
    spawnIndex = 0;
    currentSetType = TYPE_BASE;
    waitingBetweenSets = false;
    gateOrbIndex = -1;
    heavyHP = 10;
    forceWaveReset = false;
    gWave = 1;
  }


  // Post-Heavy small rest
  if (restUntil != 0) {
    if ((long)(now - restUntil) < 0) return;
    restUntil = 0;
  }

  // If waiting for Heavy to die, poll and exit
  if (waitingHeavyDeath) {
    for (int i = 0; i < MAX_ORBS; i++) {
      if ((orbs[i].flags & ORB_ACTIVE) && orbs[i].type == TYPE_HEAVY) {
        nextDue = now + 10;
        return;
        orbs[i].flags = 0;
      }
    }
    // Boss down → short rest then next wave
    waitingHeavyDeath = false;
    // 1s silence before banner
    restUntil = now + 1000;
    wave++;
    waveInit = false;
    // schedule banner for next wave after the pre-silence
    waveBannerNum = wave;
    waveBannerStartAt = now + 1000;  // start banner after 1s silence
    scheduleEntryOnBannerEnd = false;
    nextDue = restUntil;
    return;
  }

  // Wave init
  if (!waveInit) {
    setsBeforeHeavy = 8 + (wave - 1);  // tune as you like
    setIndex = 0;
    membersLeft = 0;
    membersTotal = 0;
    spawnIndex = 0;
    currentSetType = TYPE_BASE;
    heavyHP = 10 + (int)(wave - 1);
    waitingBetweenSets = false;
    gateOrbIndex = -1;
    waveInit = true;
  }

  // Inter-set event gate: wait until the tracked orb crosses mid X or dies
  if (waitingBetweenSets) {
    bool proceed = false;
    if (gateOrbIndex >= 0 && gateOrbIndex < MAX_ORBS && (orbs[gateOrbIndex].flags & ORB_ACTIVE)) {
      int gateX = 80;
      if (orbs[gateOrbIndex].x <= gateX) {
        proceed = true;
      }
    } else {
      // The tracked enemy died or index invalid → proceed
      proceed = true;
    }
    if (!proceed) {
      nextDue = now + 10;
      return;
    }
    // Open the gate
    waitingBetweenSets = false;
    gateOrbIndex = -1;
  }

  // If we are not inside a set, choose the next set (or Heavy)
  if (membersLeft == 0) {
    if (setIndex >= setsBeforeHeavy) {
      // Spawn Heavy (single-member "set")
      int idx = findFreeOrb();
      if (idx < 0) {
        nextDue = now + 20;
        return;
      }
      Orb &o = orbs[idx];
      o.type = TYPE_HEAVY;
      o.r = 9;
      o.vx = 2;
      o.vy = 1;
      int y = random(12, SCREEN_HEIGHT - 12);
      o.y = y;
      o.spawnX = SCREEN_WIDTH + random(10, 24);
      o.x = o.spawnX;
      o.health = heavyHP;
      heavyLaser.shots_until_laser = (uint8_t)(heavyLaser.shots_until_laser + 4);
      int targetX = SCREEN_WIDTH - (SCREEN_WIDTH / 3);
      o.minX = targetX - 6;
      if (o.minX < SCREEN_WIDTH / 2) o.minX = SCREEN_WIDTH / 2;
      o.maxX = targetX + 6;
      if (o.maxX > SCREEN_WIDTH - o.r - 2) o.maxX = SCREEN_WIDTH - o.r - 2;
      o.minY = o.r + 2 - 5;
      o.maxY = SCREEN_HEIGHT - o.r - 2 + 5;
      unsigned long n2 = now;
      o.nextShotDue = frame16 + ms2f(300);
      o.nextBurstDue = frame16 + ms2f(86400000UL);  // disabled periodic burst
      o.flags |= ORB_SHOT;
      o.flags |= ORB_ACTIVE;
      o.flags &= ~ORB_ENTERED;

      waitingHeavyDeath = true;
      nextDue = now + 10;
      return;
    } else {

      // Decide set pattern (per-wave composition)
      uint8_t t, cnt;
      if (gWave <= 2) {
        // Waves 1–2: alternate BASE / DODGER
        if ((setIndex % 2) == 0) t = TYPE_BASE;
        else t = TYPE_DODGER;
      } else if (gWave == 3) {
        // Wave 3: cycle B -> D -> G
        uint8_t mod = (setIndex % 3);
        if (mod == 0) t = TYPE_BASE;
        else if (mod == 1) t = TYPE_DODGER;
        else t = TYPE_GRENADE;
      } else {
        // Wave >= 4: cycle B -> D -> G
        uint8_t mod = (setIndex % 3);
        if (mod == 0) t = TYPE_BASE;
        else if (mod == 1) t = TYPE_DODGER;
        else t = TYPE_GRENADE;
      }
      // Per-type set sizes by wave (grow per-wave up to max)
      if (t == TYPE_BASE) {
        int c = 2 + ((int)gWave - 1);
        if (c > 4) c = 4;
        if (c < 2) c = 2;
        cnt = (uint8_t)c;
      } else if (t == TYPE_DODGER) {
        int c = 2 + ((int)gWave - 1);
        if (c > 3) c = 3;
        if (c < 2) c = 2;
        cnt = (uint8_t)c;
      } else if (t == TYPE_GRENADE) {
        int eff = ((int)gWave < 3) ? 0 : ((int)gWave - 3);
        int c = 1 + eff;
        if (c > 3) c = 3;
        if (c < 1) c = 1;
        cnt = (uint8_t)c;
      }
      currentSetType = t;
      membersLeft = cnt;
      membersTotal = cnt;
      spawnIndex = 0;
      setIndex++;
      // Initialize lane permutation params for this set (random order, even spacing)
      laneN = (cnt > 6) ? 6 : cnt;
      if (laneN <= 1) {
        permA = 1;
        permB = 0;
      } else {
        // choose permA co-prime with laneN (small loop; laneN ≤ 6)
        uint8_t a = (uint8_t)random(1, laneN);
        if (a == 0) a = 1;
        // ensure co-prime: adjust until gcd(a,laneN)==1
        uint8_t xx = a, yy = laneN;
        while (yy) {
          uint8_t t = xx % yy;
          xx = yy;
          yy = t;
        }
        if (xx != 1) { a = (a % (laneN - 1)) + 1; }
        xx = a;
        yy = laneN;
        while (yy) {
          uint8_t t = xx % yy;
          xx = yy;
          yy = t;
        }
        if (xx != 1) { a = 1; }  // final fallback
        permA = a;
        permB = (uint8_t)random(0, laneN);
      }

      // No return here; immediately fall-through to spawn the first member of this set
    }
  }

  // Alive caps (avoid overcrowding)
  int aliveBase = 0, aliveDodger = 0, aliveGrenade = 0;
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) {
      if (orbs[i].type == TYPE_BASE) aliveBase++;
      else if (orbs[i].type == TYPE_DODGER) aliveDodger++;
      else if (orbs[i].type == TYPE_GRENADE) aliveGrenade++;
      else if (orbs[i].type == TYPE_HEAVY) {
        waitingHeavyDeath = true;
        nextDue = now + 10;
        return;
      }
    }
  if (currentSetType == TYPE_BASE) {
    if (aliveBase >= 6) {
      setIndex++;
      nextDue = now + 20;
      return;
    }
  } else if (currentSetType == TYPE_DODGER) {
    if (aliveDodger >= 5) {
      setIndex++;
      nextDue = now + 20;
      return;
    }
  } else if (currentSetType == TYPE_GRENADE) {
    if (aliveGrenade >= 5) {
      setIndex++;
      nextDue = now + 20;
      return;
    }
  }

  // Need a free slot
  int idx = findFreeOrb();
  if (idx < 0) {
    nextDue = now + 20;
    return;
  }

  // Ordered Y for this spawn (even spacing in a safe band)
  Orb &o = orbs[idx];
  int yMin = (currentSetType == TYPE_BASE) ? 8 : 10;
  int yMax = (currentSetType == TYPE_BASE) ? (SCREEN_HEIGHT - 8) : (SCREEN_HEIGHT - 10);
  if (yMax < yMin) yMax = yMin;
  int span = (yMax - yMin);
  int positions = (membersTotal > 0) ? membersTotal : 1;
  // Permuted index for random order with even spacing
  int kRaw = (spawnIndex < positions) ? spawnIndex : (positions - 1);
  int n = (laneN > 0) ? laneN : positions;
  int kPerm = (n > 1) ? ((int)((permA * kRaw + permB) % n)) : 0;
  int y = yMin + ((kPerm + 1) * span) / ((n > 0 ? n : 1) + 1);

  if (currentSetType == TYPE_BASE) {
    o.type = TYPE_BASE;
    o.r = 5;
    o.vx = 2;
    o.vy = 0;
    o.y = y;
    o.spawnX = SCREEN_WIDTH + 16;
    o.x = o.spawnX;
    o.health = 2;
    o.flags = 0;
    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
  } else if (currentSetType == TYPE_GRENADE) {
    o.type = TYPE_GRENADE;
    o.r = 4;
    o.vx = 3;
    o.vy = 0;
    o.y = y;
    o.spawnX = SCREEN_WIDTH + random(6, 24);
    o.x = o.spawnX;
    o.health = 1;
    o.flags = 0;
    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
    int minX = (SCREEN_WIDTH * 25) / 100;
    int maxX = (SCREEN_WIDTH * 90) / 100;
    if (maxX < minX) {
      int tmp = minX;
      minX = maxX;
      maxX = tmp;
    }
    o.explodeX = random(minX, maxX);
  } else {
    o.type = TYPE_DODGER;
    o.r = 4;
    o.vx = 3;
    o.vy = (random(0, 2) == 0) ? +1 : -1;
    o.y = y;
    o.spawnX = SCREEN_WIDTH + random(6, 24);
    o.x = o.spawnX;
    o.health = 1;
    o.flags = 0;
    o.flags |= ORB_ACTIVE;
    o.flags &= ~ORB_ENTERED;
  }

  // Advance indices and schedule next spawn
  spawnIndex++;
  membersLeft--;

  if (membersLeft > 0) {
    // Same-set gap: B wider (3x), D normal (2x)
    unsigned long g = (currentSetType == TYPE_BASE) ? 500UL : (2UL * gapBaseD);
    nextDue = now + g;
  } else {
    // Set finished → start inter-set event gate
    waitingBetweenSets = true;
    gateOrbIndex = idx;  // track the last spawned enemy of this set
    nextDue = now + 10;
  }
}

void updateOrbs();

// Draw a tiny right-pointing player-like ship (smaller) at (x,y) with y as vertical centerline

void drawLifeIcon(int x, int y) {
  // 6x5 bitmap (x=on, o=off)
  // xooooo
  // xxxxxo
  // oxxxxx
  // ooxxoo
  // ooxooo
  static const uint8_t PROGMEM rows[5] = { 0b100000, 0b111110, 0b011111, 0b001100, 0b001000 };
  for (int iy = 0; iy < 5; iy++) {
    uint8_t bits = pgm_read_byte(&rows[iy]);
    for (int ix = 0; ix < 6; ix++) {
      if (bits & (1 << (5 - ix))) display.drawPixel(x + ix, y + iy, SSD1306_WHITE);
    }
  }
}
void drawPowerupIcon(int x, int y, uint8_t type) {
  if (type > 2) type = 0;
  for (uint8_t r = 0; r < 10; r++) {
    uint16_t rowBits = pgm_read_word(&PU_BMP[type][r]);  // 10 bits
    for (uint8_t c = 0; c < 10; c++) {
      if (rowBits & (1u << (9 - c))) {
        int px = x + c;
        int py = y + r;
        if (px >= 0 && px < (int)display.width() && py >= 0 && py < (int)display.height())
          display.drawPixel(px, py, SSD1306_WHITE);
      }
    }
  }
}

void maybeSpawnPowerupAt(int x, int y) {
  for (int k = 0; k < 2; k++) {
    if (!pu[k].active) {
      pu[k].x = x;
      pu[k].y = y;
      pu[k].vx = -2;
      pu[k].vy = 0;
      pu[k].type = (uint8_t)random(0, 3);
      pu[k].phase = 0;
      pu[k].active = true;
      return;
    }
  }
  // both slots active: do nothing (cap=2)
}


void drawOrb(const Orb &o);

void fireBulletIfReady();
void updateBullets();
void drawPlayerBullets();

static inline void spawnBullet(int x, int y, int vx, int vy) {
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bulletActive[i]) {
      bulletActive[i] = true;
      bulletX[i] = x;
      bulletY[i] = y;
      bulletVy[i] = (int8_t)vy;
      break;
    }
  }
}

static inline void spawnPlayerShots(int x, int y) {
  const int8_t vy21 = 3;  // ~tan(20-25deg) * bulletSpeed (~8)
  if (gShootMode == PU_TRIPLE) {
    // center + two angled shots
    spawnBullet(x, y, +bulletSpeed, 0);
    spawnBullet(x, y - 1, +bulletSpeed, -vy21);
    spawnBullet(x, y + 1, +bulletSpeed, +vy21);
  } else {
    spawnBullet(x, y, +bulletSpeed, 0);
  }
}


void spawnEnemyBullet(int x, int y);                  // left shot
void spawnEnemyBullet(int x, int y, int vx, int vy);  // generic
void updateEnemyBullets();
void drawEnemyBullets();

void spawnExplosion(int x, int y, bool big);
void updateExplosions();
void drawExplosions();
void spawnHit(int x, int y);
void updateHits();
void drawHits();

// ==== Heavy Laser prototypes (imported from 39-2) ====
void updateHeavyLaser_Hit();
void drawHeavyLaser();


void onBulletHitOrb(int b, int i);
void onOrbDestroyed(int i);

void playerTakeHit();
void drawHeavyLaser();

// ---------------- Helpers ----------------
static inline int findFreeOrb() {
  for (int i = 0; i < MAX_ORBS; i++)
    if (!(orbs[i].flags & ORB_ACTIVE)) return i;
  return -1;
}
static inline bool anyHeavyActive() {
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE) && orbs[i].type == TYPE_HEAVY) return true;
  return false;
}

void playerTakeHit() {
  if (playerInv || playerExploding || gameOver) return;

  // visual hit on player
  spawnHit(planeX, planeY);

  playerHits++;
  if (playerHits < 3) {
    // Start invul + blink: immune during blinking
    playerInv = true;
    playerVisible = true;
    playerBlinkCount = 0;
    playerNextBlink = millis() + 125;
  } else {
    // Third hit -> explode, then either respawn or game over
    playerHits = 0;
    playerExploding = true;
    playerVisible = false;
    playerInv = true;  // immune through explosion and respawn start
    spawnExplosion(planeX, planeY, true);

    // ---- Lives / GameOver logic ----
    if (lives > 0) {
      lives--;  // consume one of the 3 lives
    } else {
      gameOver = true;  // 4th explosion -> Game Over
    }

    playerExplodeUntil = millis() + 2000;  // 2 seconds
  }
}

void updatePlayerBlink() {
  if (!playerInv) return;
  unsigned long now = millis();
  if ((long)(now - playerNextBlink) >= 0) {
    playerVisible = !playerVisible;
    playerBlinkCount++;
    playerNextBlink = now + 125;
    if (playerBlinkCount >= 6) {  // 3 blinks
      playerInv = false;
      playerVisible = true;
    }
  }
}

void updatePlayerExplode() {
  if (!playerExploding) return;
  unsigned long now = millis();
  if ((long)(now - playerExplodeUntil) >= 0) {
    playerExploding = false;
    if (!gameOver) {
      // Respawn (not game over): reset mode and start entry
      gShootMode = PU_NORMAL;  // reset on respawn
      startPlayerEntry();      // start entry after respawn
      playerVisible = true;
      playerBlinkCount = 0;
      playerNextBlink = now + 125;
    } else {
      // Final death (Game Over pending): no respawn visuals
      playerEntering = false;
      playerVisible = false;
      playerInv = false;
    }
  }
}

void updatePlayerEnter() {
  if (!playerEntering) return;
  unsigned long now = millis();
  unsigned long elapsed = now - playerEnterStart;
  if (elapsed >= enterDuration) {
    planeX = targetPlaneX;
    playerEntering = false;
    spawnHold = false;
    playerInv = true;
    playerVisible = true;
    playerBlinkCount = 0;
    playerNextBlink = now + 125;
  } else {
    float t = (float)elapsed / enterDuration;
    planeX = -12 + (int)(t * (targetPlaneX + 12));
  }
}

void checkPlayerDamage() {
  if (gameOver || playerInv || playerExploding) return;
  // Enemy bullets -> player
  for (int i = 0; i < MAX_EBUL; i++)
    if (ebul[i].active) {
      int dx = ebul[i].x - planeX;
      int dy = ebul[i].y - planeY;
      if (dx * dx + dy * dy <= 25) {  // ~5px radius
        ebul[i].active = false;
        playerTakeHit();
        return;
      }
    }
  // Orbs (enemies) -> player (point-circle approx)
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) {
      int dx = orbs[i].x - planeX;
      int dy = orbs[i].y - planeY;
      int rr = orbs[i].r + 2;
      if (dx * dx + dy * dy <= rr * rr) {
        if (orbs[i].type == TYPE_GRENADE) {
          spawnExplosion(orbs[i].x, orbs[i].y, true);
          orbs[i].flags &= ~ORB_ACTIVE;
        }
        playerTakeHit();
        return;
      }
    }
}

// ---------------- Spawners ----------------
void spawnOrb() {
  unsigned long now = millis();
  if (now - lastOrbSpawn < minOrbGapMs) return;
  int idx = findFreeOrb();
  if (idx < 0) return;
  Orb &o = orbs[idx];
  o.type = TYPE_BASE;
  o.r = 5;
  o.vx = 2;
  o.vy = 0;
  int y = random(8, SCREEN_HEIGHT - 8);
  o.spawnX = SCREEN_WIDTH + random(10, 30);
  o.x = o.spawnX;
  o.y = y;
  o.health = 2;
  o.flags = 0;
  o.flags |= ORB_ACTIVE;
  o.flags &= ~ORB_ENTERED;
  lastOrbSpawn = now;
}





// ---------------- Updates ----------------
void updateOrbs() {
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) {
      Orb &o = orbs[i];
      if (o.type == TYPE_HEAVY) {
        if (o.x > o.maxX) {
          o.x -= o.vx;
        } else {
          // LEFT-EDGE GUARDIAN: never allow Heavy to exit from left
          const int LEFT_GUARD = o.r + 1;
          if (o.x - o.r <= 1) {
            o.x = LEFT_GUARD;
            if (o.vx <= 0) o.vx = 2;  // force right
            int midY = (o.minY + o.maxY) / 2;
            // steer diagonally to avoid sticking in the top-left/bottom-left corner
            o.vy = (o.y <= midY) ? +1 : -1;
          }

          if (heavyLaser.active && heavyLaser.idx == i) {
            // Laser active: X frozen, move only along Y without reversing; extended Y range (±5)
            int minYExt = o.minY - 5;
            int maxYExt = o.maxY + 5;
            o.y += o.vy;
            if (o.y < minYExt) o.y = minYExt;  // no vy flip
            if (o.y > maxYExt) o.y = maxYExt;  // no vy flip
          } else {
            o.x += o.vx;
            o.y += o.vy;
            if (o.x < o.minX) {
              o.x = o.minX;
              o.vx = +1;
            }
            if (o.x > o.maxX) {
              o.x = o.maxX;
              o.vx = -1;
            }
            if (o.y < o.minY) {
              o.y = o.minY;
              o.vy = +1;
            }
            if (o.y > o.maxY) {
              o.y = o.maxY;
              o.vy = -1;
            }

            // HARD LEFT CLAMP: Heavy must never leave from the left edge
            if (o.x - o.r < 0) {
              o.x = o.r;
              if (o.vx < 0) o.vx = -o.vx;  // bounce to the right if needed (doesn't affect hit knockback rule)
            }
          }
          // Entry/Clamp logic (minimal, brace-safe)
          if (!(o.flags & ORB_ENTERED) && (o.x + o.r <= SCREEN_WIDTH - 1)) o.flags |= ORB_ENTERED;
          if (!(o.flags & ORB_ENTERED) && o.vx > 0) o.vx = -o.vx;  // before entry, never go right
          if ((o.flags & ORB_ENTERED) && (o.x + o.r > SCREEN_WIDTH - 1)) {
            o.x = SCREEN_WIDTH - 1 - o.r;
            if (o.vx > 0) o.vx = -o.vx;
          }
          if (o.x - o.r < 0) {
            o.x = o.r;
            if (o.vx < 0) o.vx = -o.vx;
          }
          unsigned long now = millis();
          if (due16(o.nextShotDue, frame16)) {
            if (!heavyLaser.active && heavyLaser.idx == 255 && heavyLaser.shots_until_laser == 0 && gWave >= 3) {
              startHeavyLaser(i);
              o.nextShotDue = frame16 + ms2f(1200);
            } else {
              spawnEnemyBullet(o.x - o.r - 1, o.y, -3, 0);
              o.nextShotDue = frame16 + ms2f(300);
              if (!heavyLaser.active && heavyLaser.idx == 255 && heavyLaser.shots_until_laser > 0) heavyLaser.shots_until_laser--;
            }
          }
          if (due16(o.nextBurstDue, frame16)) {
            // PATCH: 8-way around (equal speed magnitude), only if pool has room
            int freeCnt = 0;
            for (int k = 0; k < MAX_EBUL; k++)
              if (!ebul[k].active) freeCnt++;
            if (freeCnt >= 8) {

              spawnRadial8_DIR(o.x, o.y);
            }
            o.nextBurstDue = frame16 + ms2f(86400000UL);  // disabled periodic burst
          }
        }
      } else {
        o.x -= o.vx;

        // --- GRENADE ---
        if (o.type == TYPE_GRENADE) {
          if (!(o.flags & ORB_ENTERED) && (o.x + o.r <= SCREEN_WIDTH - 1)) o.flags |= ORB_ENTERED;
          if ((o.flags & ORB_ENTERED) && o.x <= o.explodeX) {
            spawnExplosion(o.x, o.y, true);
            // 8-way burst (uses same spawnEnemyBullet as Heavy does)
            {
              const int8_t d8[8][2] = { { -3, 0 }, { -2, -2 }, { 0, -3 }, { +2, -2 }, { +3, 0 }, { +2, +2 }, { 0, +3 }, { -2, +2 } };
              for (int k = 0; k < 8; k++) { spawnEnemyBullet(o.x, o.y, d8[k][0], d8[k][1]); }
            }
            o.flags &= ~ORB_ACTIVE;
            continue;
          }
          if (o.x + o.r < 0) o.flags &= ~ORB_ACTIVE;
          continue;
        }
        if (o.type == TYPE_DODGER) {
          o.y += o.vy;
          int m = o.r + 1;
          if (o.y < m) {
            o.y = m;
            o.vy = +1;
          }
          if (o.y > SCREEN_HEIGHT - m) {
            o.y = SCREEN_HEIGHT - m;
            o.vy = -1;
          }
          if (!(o.flags & ORB_SHOT)) {
            int progressed = o.spawnX - o.x;
            if (progressed >= 25) {
              o.flags |= ORB_SHOT;
              if (random(0, 2) == 0) spawnEnemyBullet(o.x - o.r - 1, o.y);
            }
          }
        }
        if (o.x + o.r < 0) o.flags &= ~ORB_ACTIVE;
      }
    }
}

// ---------------- Drawing ----------------
void drawOrb(const Orb &o) {
  if (!(o.flags & ORB_ACTIVE)) return;
  display.drawCircle(o.x, o.y, o.r, SSD1306_WHITE);
  if (o.type == TYPE_GRENADE) {
    // blink inner dot at center (~toggle every ~16 frames)
    if ((frame16 & 4) == 0) display.drawPixel(o.x, o.y, SSD1306_WHITE);
  } else {
    int hx = o.x + (o.r > 4 ? 2 : 1);
    int hy = o.y - (o.r > 4 ? 2 : 1);
    display.drawPixel(hx, hy, SSD1306_WHITE);
  }
}

// ---------------- Explosions ----------------
void spawnExplosion(int cx, int cy, bool big) {
  for (int i = 0; i < MAX_EXPL; i++)
    if (!expl[i].active) {
      expl[i].active = true;
      expl[i].x = cx;
      expl[i].y = cy;
      expl[i].t = 0;
      if (big) {
        expl[i].dr = 2;
        expl[i].life = 6;
        expl[i].delay2 = 2;
      } else {
        expl[i].dr = 2;
        expl[i].life = 4;
        expl[i].delay2 = 1;
      }
      break;
    }
}

void spawnExplosionHeavy(int cx, int cy) {
  for (int i = 0; i < MAX_EXPL; i++)
    if (!expl[i].active) {
      expl[i].active = true;
      expl[i].x = cx;
      expl[i].y = cy;
      expl[i].t = 2;
      expl[i].dr = 2;
      expl[i].life = 6;
      expl[i].delay2 = 2;
      break;
    }
}

void updateExplosions() {
  for (int i = 0; i < MAX_EXPL; i++)
    if (expl[i].active) {
      expl[i].t++;
      if (expl[i].life) expl[i].life--;
      else expl[i].active = false;
    }
}
void drawExplosions() {
  for (int i = 0; i < MAX_EXPL; i++)
    if (expl[i].active) {
      uint8_t r1 = expl[i].t * expl[i].dr;
      display.drawCircle(expl[i].x, expl[i].y, r1, SSD1306_WHITE);
      if (expl[i].t > expl[i].delay2) {
        uint8_t r2 = (expl[i].t - expl[i].delay2) * expl[i].dr;
        if (expl[i].life <= 1) r2 += 3;
        display.drawCircle(expl[i].x, expl[i].y, r2, SSD1306_WHITE);
      }
      display.drawPixel(expl[i].x + r1, expl[i].y, SSD1306_WHITE);
      display.drawPixel(expl[i].x - r1, expl[i].y, SSD1306_WHITE);
      display.drawPixel(expl[i].x, expl[i].y + r1, SSD1306_WHITE);
      display.drawPixel(expl[i].x, expl[i].y - r1, SSD1306_WHITE);
    }
}

// ---------------- Hit Sparks ----------------
void spawnHit(int cx, int cy) {
  for (int i = 0; i < MAX_HITS; i++)
    if (!hits[i].active) {
      hits[i].active = true;
      hits[i].x = cx;
      hits[i].y = cy;
      hits[i].len = 5;
      break;
    }
}
void updateHits() {
  for (int i = 0; i < MAX_HITS; i++)
    if (hits[i].active) {
      if (hits[i].len < 7) hits[i].len++;
      else hits[i].active = false;
    }
}
static inline void drawCross(int cx, int cy, uint8_t len) {
  int h = len / 2;
  display.drawFastHLine(cx - h, cy, len, SSD1306_WHITE);
  display.drawFastVLine(cx, cy - h, len, SSD1306_WHITE);
}
void drawHits() {
  for (int i = 0; i < MAX_HITS; i++)
    if (hits[i].active) drawCross(hits[i].x, hits[i].y, hits[i].len);
}

// ---------------- Player bullets ----------------
void fireBulletIfReady() {
  if (playerExploding || playerEntering || !playerVisible) return;  // block until visible

  unsigned long now = millis();
  // Base interval uses bulletInterval; FAST halves it.
  unsigned long interval = bulletInterval;
  if (gShootMode == PU_FAST) {
    interval = (bulletInterval > 1) ? (bulletInterval >> 1) : 1;  // clamp
  }

  if (now - lastBulletTime >= interval) {
    lastBulletTime = now;
    // Spawn based on current shoot mode (single or triple)
    spawnPlayerShots(planeX + 10, planeY);
  }
}

void updateBullets() {
  for (int i = 0; i < MAX_BULLETS; i++)
    if (bulletActive[i]) {
      bulletX[i] += bulletSpeed;
      bulletY[i] = (int8_t)(bulletY[i] + bulletVy[i]);
      if (bulletX[i] > SCREEN_WIDTH || bulletY[i] < 0 || bulletY[i] >= SCREEN_HEIGHT) bulletActive[i] = false;
    }
}
void drawPlayerBullets() {
  for (int i = 0; i < MAX_BULLETS; i++)
    if (bulletActive[i]) display.drawFastHLine(bulletX[i], bulletY[i], 3, SSD1306_WHITE);
}

// ---------------- Enemy bullets ----------------
void spawnEnemyBullet(int x, int y) {
  spawnEnemyBullet(x, y, -4, 0);
}
void spawnEnemyBullet(int x, int y, int vx, int vy) {
  // Do not fire until player is fully on-screen
  // Speed-up: +1 magnitude on each non-zero component
  if (vx > 0) vx += 1;
  else if (vx < 0) vx -= 1;
  if (vy > 0) vy += 1;
  else if (vy < 0) vy -= 1;
  if (vx == 0 && vy == 0) vx = -2;
  for (int i = 0; i < MAX_EBUL; i++)
    if (!ebul[i].active) {
      ebul[i].active = true;
      ebul[i].x = x;
      ebul[i].y = y;
      ebul[i].vx = (int8_t)vx;
      ebul[i].vy = (int8_t)vy;
      break;
    }
}
void updateEnemyBullets() {
  for (int i = 0; i < MAX_EBUL; i++)
    if (ebul[i].active) {
      ebul[i].x += ebul[i].vx;
      ebul[i].y += ebul[i].vy;
      if (ebul[i].x < -2 || ebul[i].x > SCREEN_WIDTH + 2 || ebul[i].y < -2 || ebul[i].y > SCREEN_HEIGHT + 2) ebul[i].active = false;
    }
}
void drawEnemyBullets() {
  for (int i = 0; i < MAX_EBUL; i++)
    if (ebul[i].active) {
      display.drawPixel(ebul[i].x, ebul[i].y, SSD1306_WHITE);
      display.drawPixel(ebul[i].x + 1, ebul[i].y, SSD1306_WHITE);
      display.drawPixel(ebul[i].x, ebul[i].y + 1, SSD1306_WHITE);
      display.drawPixel(ebul[i].x + 1, ebul[i].y + 1, SSD1306_WHITE);
    }
}

// ---------------- Collisions (player bullets ↔ orbs) ----------------

void onBulletHitOrb(int b, int i) {
  spawnHit(bulletX[b], bulletY[b]);
  Orb &o = orbs[i];
  if (o.type == TYPE_HEAVY) {
    // Pull back 5px opposite to movement direction, without changing velocity
    if (o.vx < 0) o.x += 5;       // moving left, push right
    else if (o.vx > 0) o.x -= 5;  // moving right, push left
    if (o.x < o.r) o.x = o.r;
    if (o.x > SCREEN_WIDTH - o.r) o.x = SCREEN_WIDTH - o.r;

    // Heavy left-edge guardian after hit
    if (o.type == TYPE_HEAVY) {
      const int LEFT_GUARD = o.r + 1;
      if (o.x < LEFT_GUARD) { o.x = LEFT_GUARD; }
      if (o.vx <= 0) o.vx = 2;
      int midY = (o.minY + o.maxY) / 2;
      o.vy = (o.y <= midY) ? +1 : -1;

      // Burst on every hit (Heavy): 8-way scatter if pool allows
      {
        int freeCnt = 0;
        for (int k = 0; k < MAX_EBUL; k++)
          if (!ebul[k].active) freeCnt++;
        if (freeCnt >= 8) {

          spawnRadial8_DIR(o.x, o.y);
        }
      }
    }

  } else {
    o.x += 5;  // original behavior for others
  }
}

void onOrbDestroyed(int i) {
  if (orbs[i].type == TYPE_HEAVY) {
    maybeSpawnPowerupAt(orbs[i].x, orbs[i].y);
  } else if (random(6) == 0) {
    maybeSpawnPowerupAt(orbs[i].x, orbs[i].y);
  }

  // scoring
  if (orbs[i].type == TYPE_HEAVY) score += 25;
  else if (orbs[i].type == TYPE_DODGER) score += 3;
  else score += 2;
  // explosions
  if (orbs[i].type == TYPE_HEAVY) spawnExplosionHeavy(orbs[i].x, orbs[i].y);
  else spawnExplosion(orbs[i].x, orbs[i].y, true);


  // --- Basic (TYPE_BASE) random radial burst from Wave >= 2 ---
  if (orbs[i].type == TYPE_BASE) {
    if (gWave >= 2) {
      int chance = 40 + 5 * ((int)gWave - 2);  // Wave 2:40%, Wave 3:+5%, Wave 4:+10%, ...
      if (random(100) < chance) {
        int freeCnt = 0;
        for (int k = 0; k < MAX_EBUL; k++)
          if (!ebul[k].active) freeCnt++;
        if (freeCnt >= 8) {

          spawnRadial8_DIR(orbs[i].x, orbs[i].y);
        }
      }
    }
  }
  // --- Dodger (TYPE_DODGER) random radial burst from Wave >= 5 ---
  if (orbs[i].type == TYPE_DODGER) {
    if (gWave >= 5) {
      int chance = 40 + 5 * ((int)gWave - 5);  // Wave 5:40%, Wave 6:+5%, Wave 7:+10%, ...
      if (random(100) < chance) {
        int freeCnt = 0;
        for (int k = 0; k < MAX_EBUL; k++)
          if (!ebul[k].active) freeCnt++;
        if (freeCnt >= 8) {
          spawnRadial8_DIR(orbs[i].x, orbs[i].y);
        }
      }
    }
  }
}

void checkPlayerBulletHits() {
  for (int b = 0; b < MAX_BULLETS; b++)
    if (bulletActive[b]) {
      for (int i = 0; i < MAX_ORBS; i++)
        if ((orbs[i].flags & ORB_ACTIVE)) {
          int dx = bulletX[b] - orbs[i].x, dy = bulletY[b] - orbs[i].y;
          int rr = orbs[i].r + 1;
          if (dx * dx + dy * dy <= rr * rr) {
            bulletActive[b] = false;
            onBulletHitOrb(b, i);
            if (orbs[i].health > 1) orbs[i].health--;
            else {
              onOrbDestroyed(i);
              orbs[i].flags &= ~ORB_ACTIVE;
            }
            break;
          }
        }
    }
}

// ---------------- Setup / Loop ----------------

void startPlayerEntry() {
  planeX = -12;                // start off-screen left
  planeY = SCREEN_HEIGHT / 2;  // ensure Y-center on respawn
  targetPlaneX = 10;           // normal position
  playerEntering = true;
  playerEnterStart = millis();
  playerInv = true;
  playerVisible = true;
  playerBlinkCount = 0;
  playerNextBlink = millis() + 125;  // faster blink
}

// Reset gameplay state
void resetGame() {
  gNewHighGameOver = false;
  gShootMode = PU_NORMAL;  // reset shot mode on respawn

  // Clear enemy bullets
  for (int i = 0; i < MAX_EBUL; i++) {
    ebul[i].active = false;
    ebul[i].x = 0;
    ebul[i].y = 0;
    ebul[i].vx = 0;
    ebul[i].vy = 0;
  }

  planeX = 10;
  planeY = SCREEN_HEIGHT / 2;
  playerInv = false;
  playerVisible = false;
  playerBlinkCount = 0;
  playerNextBlink = 0;
  playerHits = 0;
  gameOver = false;
  playerExploding = false;
  playerEntering = false;
  playerExplodeUntil = 0;
  targetPlaneX = 0;

  score = 0;
  lives = 3;

  lastBulletTime = 0;
  for (int i = 0; i < MAX_BULLETS; i++) {
    bulletActive[i] = false;
    bulletX[i] = 0;
    bulletY[i] = 0;
  }
  for (int i = 0; i < MAX_EBUL; i++) {
    ebul[i].active = false;
    ebul[i].x = ebul[i].y = ebul[i].vx = ebul[i].vy = 0;
  }
  for (int i = 0; i < MAX_ORBS; i++) { orbs[i].flags &= ~ORB_ACTIVE; }

  lastOrbSpawn = 0;
  lastDodgerSpawn = 0;
  lastHeavySpawn = 0;
  seqIndex = 0;
  lastSeqSpawn = 0;

  for (int i = 0; i < MAX_EXPL; i++) expl[i].active = false;
  for (int i = 0; i < MAX_HITS; i++) hits[i].active = false;

#if BG_ZIGZAG
  bg.active = false;
#endif

  // startPlayerEntry(); // moved: will be called after Wave 1 banner
}

// ================= D3 Deep Sleep / Wake (one-press sleep, one-press wake) ===============
volatile bool wokeFromSleep = false;  // set in ISR when D3 pressed during sleep

static void drawFullBlack() {
  display.clearDisplay();
  display.display();
}
static void drawByeBigCentered() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  int w = 6 * 2 * 3;  // approximate width for 3 chars at size 2
  int h = 8 * 2;      // height at size 2
  int x = (SCREEN_WIDTH - w) / 2;
  int y = (SCREEN_HEIGHT - h) / 2;
  display.setCursor(x, y);
  display.print(F("bye"));
  display.display();
}
void wakeISR() {
  wokeFromSleep = true;
}

static void enterDeepSleep() {
  // Tell user
  drawByeBigCentered();
  delay(1000);
  drawFullBlack();

  // Prepare wake on D3 falling
  wokeFromSleep = false;
  pinMode(SLEEP_BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SLEEP_BTN), wakeISR, FALLING);

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  noInterrupts();
  // If SLEEP_BTN is D3, that's INT1 on ATmega328P; clear any pending flag.
  EIFR = (1 << INTF1);
  interrupts();
  sleep_cpu();  // sleep until D3 press

  // ---- after wake ----
  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(SLEEP_BTN));

  // consume the same press & add a grace period
  while (digitalRead(SLEEP_BTN) == LOW) { delay(5); }
  delay(500);

  // land on intro
  currentScreen = SCREEN_START;
  showPrompt = true;
}

static void handleD3EdgeSleep() {
  const unsigned long LONG_MS = 1000;
  const unsigned long DEB_MS = 25;
  bool cur = digitalRead(SLEEP_BTN);  // LOW = pressed
  unsigned long now = millis();

  // Debounce edge on D3 using F_D3_PREV timestamping
  static unsigned long d3DebounceAt = 0;
  bool prev = (gBtnFlags & F_D3_PREV) ? LOW : HIGH;
  if (cur != prev) {
    d3DebounceAt = now;
    gBtnFlags ^= F_D3_PREV;
    return;
  }
  if ((long)(now - d3DebounceAt) < DEB_MS) return;

  bool wasDown = (gBtnFlags & F_D3_WAS_DOWN);
  bool longed = (gBtnFlags & F_D3_LONG);

  // PRESS
  if (!wasDown && cur == LOW) {
    gBtnFlags |= F_D3_WAS_DOWN;
    d3PressStart = now;
    gBtnFlags &= ~F_D3_LONG;
    return;
  }
  // RELEASE
  if (wasDown && cur == HIGH) {
    unsigned long held = now - d3PressStart;
    gBtnFlags &= ~F_D3_WAS_DOWN;

    if (held >= LONG_MS) {
      if (currentScreen != SCREEN_MENU && currentScreen != SCREEN_ABOUT) {
        menuIndex = 0;
        currentScreen = SCREEN_MENU;
      }
      return;
    }

    // Short press actions
    if (currentScreen == SCREEN_MENU) {
      if (menuIndex == 0) {
        currentScreen = SCREEN_ABOUT;
      } else if (menuIndex == 1) {
        highScore = 0;
        saveHighScoreToEEPROMIfChanged();
        resetGame();
        currentScreen = SCREEN_START;
      } else {
        resetGame();
        currentScreen = SCREEN_START;
      }
    } else if (currentScreen == SCREEN_ABOUT) {
      resetGame();
      currentScreen = SCREEN_START;
    } else {
      enterDeepSleep();
    }
    return;
  }
}
// ========================================================================

void setup() {
  loadHighScoreFromEEPROM();

  currentScreen = SCREEN_START;
  pinMode(UP_BTN, INPUT_PULLUP);
  pinMode(DOWN_BTN, INPUT_PULLUP);
  pinMode(SLEEP_BTN, INPUT_PULLUP);
  delay(50);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;) {}
  }
  display.clearDisplay();
  drawDebugHUD();
  display.display();
  for (int i = 0; i < MAX_BULLETS; i++) bulletActive[i] = false;
  for (int i = 0; i < MAX_EBUL; i++) ebul[i].active = false;
  for (int i = 0; i < MAX_ORBS; i++) orbs[i].flags &= ~ORB_ACTIVE;
  for (int i = 0; i < MAX_EXPL; i++) expl[i].active = false;
  for (int i = 0; i < MAX_HITS; i++) hits[i].active = false;
  randomSeed(analogRead(0));
#if BG_ZIGZAG
  bg.active = false;
#endif
}

void loop() {
  frame16++;
  handleD3EdgeSleep();




  // ---- Menu screen ----
  if (currentScreen == SCREEN_MENU) {
    display.clearDisplay();
    clearPowerups();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Navigate
    if (upEdge()) {
      if (menuIndex == 0) menuIndex = 2;
      else menuIndex--;
    }
    if (downEdge()) { menuIndex = (menuIndex + 1) % 3; }

    // Left-aligned items at x=25px with a '>' marker for the selected one
    const int MENU_LEFT = 25;
    for (uint8_t i = 0; i < 3; i++) {
      int top = 16 + i * 12;
      if (i == menuIndex) {
        display.setCursor(MENU_LEFT - 8, top);
        display.print(F(">"));
      }
      display.setCursor(MENU_LEFT, top);
      if (i == 0) display.print(F("About"));
      else if (i == 1) display.print(F("Reset HS"));
      else display.print(F("Exit"));
    }
    display.display();
    delay(20);
    return;
  }








  // ---- About screen ----
  if (currentScreen == SCREEN_ABOUT) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Draw two centered lines manually (no helpers)
    int w = (int)display.width();
    int left1 = (w - 10 * 6) / 2;  // "created by" = 10 chars
    int left2 = (w - 14 * 6) / 2;  // "Ali Pournasseh" = 14 chars
    if (left1 < 0) left1 = 0;
    if (left2 < 0) left2 = 0;
    display.setCursor(left1, 26);
    display.print(F("created by"));
    display.setCursor(left2, 36);
    display.print(F("Ali Pournasseh"));

    display.display();
    delay(20);
    return;
  }





  // ---- Intro screen ----
  if (currentScreen == SCREEN_START) {
    if (millis() - lastBlink >= BLINK_MS) {
      lastBlink = millis();
      showPrompt = !showPrompt;
    }
    display.clearDisplay();
    clearPowerups();
    drawXbmLSB(0, 0, INTRO_BG, 128, 64, SSD1306_WHITE);
    // HS left on start
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    {
      char hbuf[16];
      ultoa(highScore, hbuf, 10);
      display.print(F("HS:"));
      display.print(hbuf);
    }
    if (showPrompt) {
      uint8_t n = 12;  // length of msg
      int left = (SCREEN_WIDTH - (int)(n * 6)) / 2;
      int top = SCREEN_HEIGHT - 8 - 1;
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(left, top);
      display.print(F("press any key"));
    }

    {
    }

    // Center credit text from PROGMEM (no RAM strings)




    display.display();

    if (anyKeyPressedEdge()) {
      resetGame();
      // Wave 1 banner then entry from left
      waveBannerActive = true;
      waveBannerNum = 1;
      waveBannerUntil = millis() + 1000;
      scheduleEntryOnBannerEnd = true;
      spawnHold = true;
      forceWaveReset = true;
      currentScreen = SCREEN_GAME;
    }
    return;
  }

  handleD3EdgeSleep();
  if (gameOver && !playerExploding) {
    clearPowerups();


    bool isNewHighFrame = (score > highScore);
    if (isNewHighFrame) {
      highScore = score;
      gNewHighGameOver = true;
    }
    saveHighScoreToEEPROMIfChanged();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // center "GAME OVER" (approx 9 chars * 6px = 54px)
    int overW = 9 * 6;
    int overX = (SCREEN_WIDTH - overW) / 2;
    int overY = (SCREEN_HEIGHT / 2) - 10;
    display.setCursor(overX, overY);
    display.print(F("GAME OVER"));

    // center score (convert then approximate width)
    char sbuf[16];
    ultoa(score, sbuf, 10);
    int len = 0;
    while (sbuf[len] && len < 15) len++;
    int scoreW = len * 6;
    int scoreX = (SCREEN_WIDTH - scoreW) / 2;
    int scoreY = overY + 12;
    display.setCursor(scoreX, scoreY);
    display.print(sbuf);

    // if new record, print "high score" centered under the score (lowercase per request)
    if (gNewHighGameOver) {
      int hsW = 10 * 6;  // "high score" = 10 chars
      int hsX = (SCREEN_WIDTH - hsW) / 2;
      int hsY = scoreY + 10;                                 // one line below the score
      if (hsY > SCREEN_HEIGHT - 8) hsY = SCREEN_HEIGHT - 8;  // clamp to visible area
      display.setCursor(hsX, hsY);
      display.print(F("high score"));
    }


    display.display();

    if (anyKeyPressedEdge()) {
      gNewHighGameOver = false;
      currentScreen = SCREEN_START;
    }
    // small non-blocking pacing
    delay(30);
    return;
  }


  // --- Wave banner & entry management ---
  // Start the wave banner when it's scheduled (after pre-silence)
  if (!waveBannerActive && waveBannerStartAt != 0) {
    if ((long)(millis() - waveBannerStartAt) >= 0) {
      waveBannerActive = true;
      waveBannerUntil = millis() + 1000;  // show banner for 1s
      waveBannerStartAt = 0;
    }
  }

  // While banner is active, or just ended, manage holds
  if (waveBannerActive) {
    if ((long)(millis() - waveBannerUntil) >= 0) {
      waveBannerActive = false;
      if (scheduleEntryOnBannerEnd) {
        startPlayerEntry();
        scheduleEntryOnBannerEnd = false;
        // spawnHold will be kept by playerEntering below
      } else {
        // Between waves: after banner, keep 0.75s silence
        postBannerHoldUntil = millis() + 750;
      }
    }
  }

  // Derive spawnHold from current conditions
  spawnHold = false;
  if (waveBannerActive) spawnHold = true;
  if (playerEntering) spawnHold = true;
  if (postBannerHoldUntil != 0) {
    if ((long)(millis() - postBannerHoldUntil) < 0) {
      spawnHold = true;
    } else {
      postBannerHoldUntil = 0;
    }
  }
  if (digitalRead(UP_BTN) == LOW && planeY > 7) planeY -= 3;
  if (digitalRead(DOWN_BTN) == LOW && planeY < SCREEN_HEIGHT - 7) planeY += 3;

  if (!spawnHold) spawnEnemiesSequenced();

  fireBulletIfReady();
  updateBullets();
  updateOrbs();
  updateHeavyLaser_Hit();
  updateEnemyBullets();
  updateExplosions();
  updateHits();
#if BG_ZIGZAG
  updateBG();
  if (!bg.active && random(500) < 3) spawnBG();
#endif

  checkPlayerBulletHits();
  checkPlayerDamage();
  updatePlayerBlink();
  updatePlayerExplode();
  updatePlayerEnter();
  updatePlayerExplode();
  updatePlayerEnter();

  display.clearDisplay();
#if BG_ZIGZAG
  drawBG();
  // ---- powerup update/draw/pickup (ported) ----
  for (int k = 0; k < 2; k++)
    if (pu[k].active) {
      pu[k].x += pu[k].vx;
      int8_t s = pgm_read_byte(&SIN32_30[pu[k].phase]);
      if ((frame16 & 1) == 0) pu[k].phase = (pu[k].phase + 1) & 31;
      int ydraw = pu[k].y + (((int)s * 2) / 3);
      if (pu[k].x < -6) pu[k].active = false;
      if (pu[k].active && (pu[k].x >= planeX - 6 && pu[k].x <= planeX + 6 && ydraw >= planeY - 6 && ydraw <= planeY + 6)) {
        gShootMode = pu[k].type;
        score += 5;
        pu[k].active = false;
      } else if (pu[k].active) {
        drawPowerupIcon(pu[k].x - 5, ydraw - 5, pu[k].type);
      }
    }


  // Wave banner overlay
  if (waveBannerActive) {
    char tbuf[12];  // "WAVE 123"
    // Build text
    strcpy(tbuf, "WAVE ");
    char nbuf[6];
    ultoa(waveBannerNum, nbuf, 10);
    strcat(tbuf, nbuf);
    int n = 5 + strlen(nbuf);
    int w = n * 6;
    int x = (SCREEN_WIDTH - w) / 2;
    int y = (SCREEN_HEIGHT / 2) - 4;
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x, y);
    display.print(tbuf);
  }
#endif
  drawHeavyLaser();
  for (int i = 0; i < MAX_ORBS; i++)
    if ((orbs[i].flags & ORB_ACTIVE)) drawOrb(orbs[i]);
  drawEnemyBullets();
  drawExplosions();
  drawHits();

  // Player plane (sprite-based)
  if (playerVisible && !playerExploding) {
    // Custom 13x8 player sprite ('x' = lit)
    static const char PROGMEM planeSprite[8][14] = {
      "xxooooooooooo",
      "xxxoooooooooo",
      "oxxxooxxxxooo",
      "oxxxxxxxoxxoo",
      "xxxxxxxxxxxxx",
      "oxxxxxxxxxxxo",
      "oooxxxxoooooo",
      "ooxxxoooooooo",
    };
    int leftX = planeX - 6;  // center sprite (13px wide)
    int topY = planeY - 4;   // 8px tall, align to center
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 13; c++) {
        char ch = pgm_read_byte(&(planeSprite[r][c]));
        if (ch == 'x') display.drawPixel(leftX + c, topY + r, SSD1306_WHITE);
      }
    }
    // 1px engine blink: 2px behind tail (left), 5px from sprite top
    {
      static unsigned long engineNext = 0;
      static bool engineOn = false;
      unsigned long _now = millis();
      if ((long)(_now - engineNext) >= 0) {
        engineOn = !engineOn;
        engineNext = _now + 250;
      }
      if (engineOn) {
        int eX = leftX - 2;
        int eY = topY + 5;
        if (eX >= 0 && eX < SCREEN_WIDTH && eY >= 0 && eY < SCREEN_HEIGHT)
          display.drawPixel(eX, eY, SSD1306_WHITE);
      }
    }
  }

  drawPlayerBullets();

  drawDebugHUD();
  display.display();
  delay(16);  // ~60fps
}

void drawDebugHUD() {
  // Score at top-left
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  {
    char sbuf[16];
    ultoa(score, sbuf, 10);
    display.print(F("S:"));
    display.print(sbuf);
  }

  // Extra life icons (top-right)
  {
    const int iconW = 8;
    const int iconY = 0;
    int x = SCREEN_WIDTH - (lives * iconW);
    for (int i = 0; i < lives; ++i) { drawLifeIcon(x + i * iconW, iconY); }
  }

  // Life bar directly under icons: 3 segments (7px), right-to-left, blink only during playerInv
  {
    const int iconW = 8;
    const int segW = iconW - 1;  // 7px
    const int barH = 2;
    const int barY = 6;  // under icons
    const int barX = SCREEN_WIDTH - (3 * iconW);
    int segLeft = (gameOver || playerExploding) ? 0 : (3 - playerHits);
    if (segLeft < 0) segLeft = 0;
    if (segLeft > 3) segLeft = 3;

    auto drawSegments = [&]() {
      int xr = barX + (3 * iconW);
      if (segLeft >= 1) {
        xr -= iconW;
        display.fillRect(xr, barY, segW, barH, SSD1306_WHITE);
      }
      if (segLeft >= 2) {
        xr -= iconW;
        display.fillRect(xr, barY, segW, barH, SSD1306_WHITE);
      }
      if (segLeft >= 3) {
        xr -= iconW;
        display.fillRect(xr, barY, segW, barH, SSD1306_WHITE);
      }
    };
    if (playerInv) {
      if (playerVisible) drawSegments();
    } else {
      drawSegments();
    }
  }


  // Heavy health bar (65% width), bottom-center, minimal markers:
  // - 1px bar (R->L)
  // - No frame/baseline
  // - Two vertical ticks (3px tall, 1px wide) at both ends
  // - Only when Heavy fully on-screen
  {
    int heavyIdx = -1;
    for (int i = 0; i < MAX_ORBS; i++) {
      if ((orbs[i].flags & ORB_ACTIVE) && orbs[i].type == TYPE_HEAVY) {
        heavyIdx = i;
        break;
      }
    }
    if (heavyIdx >= 0) {
      int hx = orbs[heavyIdx].x, hy = orbs[heavyIdx].y, rr = orbs[heavyIdx].r;
      if (hx + rr >= 0 && hx - rr < SCREEN_WIDTH) {
        const int hbW = ((int)display.width() * 65) / 100;
        const int hbH = 3;
        const int hbX = (SCREEN_WIDTH - hbW) / 2;
        const int hbY = SCREEN_HEIGHT - hbH;
        display.drawFastVLine(hbX, hbY, 3, SSD1306_WHITE);
        display.drawFastVLine(hbX + hbW - 1, hbY, 3, SSD1306_WHITE);
        int hp = orbs[heavyIdx].health;
        if (hp < 0) hp = 0;
        if (hp > HEAVY_MAX_HP) hp = HEAVY_MAX_HP;
        int fillW = (hbW * hp) / HEAVY_MAX_HP;
        if (fillW > 0) {
          int startX = hbX + (hbW - fillW);
          display.drawFastHLine(startX, hbY + 1, fillW, SSD1306_WHITE);
        }
      }
    }
  }
}

void loadHighScoreFromEEPROM() {
  uint16_t sig = (uint16_t)EEPROM.read(EE_SIG_ADDR) | ((uint16_t)EEPROM.read(EE_SIG_ADDR + 1) << 8);
  if (sig != EE_SIG_VAL) {
    // First run: write signature and zero HS
    EEPROM.update(EE_SIG_ADDR, (uint8_t)(EE_SIG_VAL & 0xFF));
    EEPROM.update(EE_SIG_ADDR + 1, (uint8_t)(EE_SIG_VAL >> 8));
    unsigned long zero = 0;
    for (int i = 0; i < 4; i++) EEPROM.update(EE_HS_ADDR + i, (uint8_t)((zero >> (8 * i)) & 0xFF));
    highScore = 0;
    return;
  }
  unsigned long v = 0;
  for (int i = 0; i < 4; i++) { v |= ((unsigned long)EEPROM.read(EE_HS_ADDR + i)) << (8 * i); }
  highScore = v;
}

void saveHighScoreToEEPROMIfChanged() {
  // Read current stored value
  unsigned long v = 0;
  for (int i = 0; i < 4; i++) { v |= ((unsigned long)EEPROM.read(EE_HS_ADDR + i)) << (8 * i); }
  if (v == highScore) return;  // nothing to do
  // Write little-endian bytes (use update to reduce wear)
  for (int i = 0; i < 4; i++) EEPROM.update(EE_HS_ADDR + i, (uint8_t)((highScore >> (8 * i)) & 0xFF));
}
