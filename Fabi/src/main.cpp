// ============================================================
//  GitHub Matrix Multi-Jahr + Scrolltext
//  Lehrstuhl Gebäude- und Raumklimatechnik · RWTH Aachen
// ============================================================
//  5 Reihen × 36 Spalten = 180 LEDs
// ============================================================

#include <Arduino.h>
#include <FastLED.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEUtils.h>
#include <BLERemoteCharacteristic.h>
#include <BLERemoteService.h>

// ── Textfarbe für Band, Jahreszahlen und Freitext ─────────────
#define TEXT_FARBE  CRGB(0, 100, 0)

#define LED_PIN        13
#define SCHALTER_PIN   32
#define TASTER_PIN     27
#define MODELICA_PIN   25
#define LOGO_PIN       26
#define LOGO_LEDS      5   // Lego-Innenbeleuchtung: 1-2 LEDs
#define HELLIGKEIT     30
#define REIHEN         5
#define SPALTEN        36
#define NUM_LEDS       (REIHEN * SPALTEN)
#define SCROLL_MS      55

#define BLE_DEVICE_NAME     "CodePlan-Hat"
#define SERVICE_UUID        "12ab34cd-56ef-7890-abcd-ef1234567890"
#define TRIGGER_CHAR_UUID   "ab12cd34-ef56-7890-1234-567890abcdef"
#define RSSI_SCHWELLE       -60
#define RSSI_WEIT           -89
#define PROXIMITY_COOLDOWN  10000
#define SYNC_DELAY_MS       500

CRGB leds[NUM_LEDS];
CRGB logoLeds[LOGO_LEDS];

inline int ledIndex(int reihe, int spalte) {
  if (reihe % 2 == 0) return reihe * SPALTEN + spalte;
  else                 return reihe * SPALTEN + (SPALTEN - 1 - spalte);
}

void logoGlow() {
  // Lego-Innenbeleuchtung: warmes Gelb als Standard
  fill_solid(logoLeds, LOGO_LEDS, CRGB(255, 135, 0));
  FastLED.show();
}

void logoFarbe(CRGB farbe) { fill_solid(logoLeds, LOGO_LEDS, farbe); FastLED.show(); }
void logoAus()              { fill_solid(logoLeds, LOGO_LEDS, CRGB::Black); FastLED.show(); }

const CRGB GITHUB[5] = {
  CRGB(0,   0,  0),
  CRGB(80, 255, 80),
  CRGB(41, 255, 41),
  CRGB(0,  100,  0),
  CRGB(0,  255,  0),
};
#define SPALTEN_2016 53
const uint8_t DATA_2016[REIHEN][SPALTEN_2016] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};
#define SPALTEN_2017 53
const uint8_t DATA_2017[REIHEN][SPALTEN_2017] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};
#define SPALTEN_2018 53
const uint8_t DATA_2018[REIHEN][SPALTEN_2018] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,2,0,0,0,0,0,0,0,0,0,0,2,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,2,0,0,0,0,0,0,0,2,2,0,0,0,0,0,0,2,0,0},
};
#define SPALTEN_2019 53
const uint8_t DATA_2019[REIHEN][SPALTEN_2019] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0},
  {0,1,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,2,1,0,0,2,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,2,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,2,0,2,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,2,0,0,1,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0},
};
#define SPALTEN_2020 53
const uint8_t DATA_2020[REIHEN][SPALTEN_2020] PROGMEM = {
  {0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,3,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,3,2,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};
#define SPALTEN_2021 53
const uint8_t DATA_2021[REIHEN][SPALTEN_2021] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,2,2,1,0,0,0,0,2,0,0,0,0,1,1,0,0,0,0,0,0},
  {0,0,0,1,1,1,0,0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,1,2,0,1,0,1,0,0,1,0,2,0,0,0,0,1,0,1},
  {0,0,0,0,0,1,1,0,0,0,1,0,0,0,0,0,0,0,2,1,0,2,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,2,0,0,1,1,1,0,0,0,2,2,0,0},
  {0,0,0,0,1,0,1,2,0,0,2,1,0,0,0,0,0,0,1,0,2,1,0,0,0,0,0,0,0,0,0,0,3,1,0,0,0,0,0,0,0,0,0,0,0,1,2,0,0,1,0,0,0},
  {0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,1,0,0,1,1,0,3,2,0,0,0,1,2,0,0,0,0,2,0,2,1,0,0,2,0,0,0},
};
#define SPALTEN_2022 53
const uint8_t DATA_2022[REIHEN][SPALTEN_2022] PROGMEM = {
  {0,0,2,0,0,0,0,0,1,0,0,0,0,2,2,0,0,2,1,0,0,0,0,0,1,0,0,0,0,0,2,0,2,3,1,2,1,0,0,0,0,0,0,1,0,0,3,0,2,3,2,1,0},
  {0,2,1,2,1,1,0,0,0,0,0,0,0,0,2,2,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,1,0,2,1,2,1,2,0,0,2,1,0,0,0,2,2,0,2,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,2,0,1,0,0,2,0,0,0,0,0,0,0,0,2,0,2,2,0,0,2,0,0,2,2,0,0,1,0,0,1,0,0,1,1,0,0,1,2,1,0,0},
  {0,2,0,0,3,0,1,0,1,0,0,0,3,0,0,0,1,2,0,0,0,0,0,0,0,2,0,0,3,2,0,0,0,0,0,2,0,0,0,0,3,3,0,0,1,2,0,0,1,0,1,2,0},
  {0,2,0,0,2,0,0,0,2,0,0,0,0,0,1,0,0,1,1,0,0,0,0,0,0,1,0,0,0,0,1,2,1,2,0,2,2,2,0,1,3,1,1,2,0,2,2,0,2,0,0,0,0},
};
#define SPALTEN_2023 53
const uint8_t DATA_2023[REIHEN][SPALTEN_2023] PROGMEM = {
  {0,0,1,0,1,2,1,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,0,0,1,1,0,1,1,0,1,0,1,0,2,1,1,1,1,1,0,0,0,0,1,1,1,1,2,2,2,0,0},
  {0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,1,0,0,1,1,0,0,2,0,0,2,1,0,1,1,0,1,0,1,1,1,2,2,2,0,0},
  {0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,1,1,0,1,0,0,0,1,0,0,0,1,1,0,0,3,0,0,0,0,1,2,1,1,0,0},
  {0,0,0,1,0,1,0,0,1,0,0,0,1,1,0,0,0,0,1,0,0,1,0,0,0,0,0,1,0,1,0,0,0,0,1,2,1,0,1,1,0,0,2,2,1,1,0,2,3,1,1,1,0},
  {0,0,1,0,1,1,2,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,1,1,0,1,0,0,1,0,1,0,0,2,1,1,3,1,1,0,0},
};
#define SPALTEN_2024 53
const uint8_t DATA_2024[REIHEN][SPALTEN_2024] PROGMEM = {
  {0,1,2,2,1,1,0,0,0,1,1,1,0,1,1,2,1,1,1,1,0,3,3,0,2,2,2,1,2,1,1,0,0,2,2,2,1,0,2,2,1,0,0,0,1,2,3,1,1,2,3,1,2},
  {1,1,2,1,1,1,0,0,0,0,0,0,1,1,1,1,0,1,2,1,1,2,2,0,2,3,3,0,3,2,1,1,1,1,2,1,1,0,2,1,0,0,0,1,1,1,1,1,0,2,2,0,2},
  {1,1,2,0,0,0,0,0,1,0,1,1,1,2,2,2,0,0,1,1,1,2,1,0,3,2,2,1,1,2,0,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,0,1,1,2,1,0,0},
  {1,1,2,1,1,0,0,1,1,0,1,1,1,1,0,2,0,1,0,1,3,1,0,1,3,3,1,0,2,2,0,1,1,1,2,0,0,1,1,1,0,1,0,1,1,1,0,2,1,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,0,0,0,1,3,2,0,0,2,3,1,0,2,2,0,0,0,1,1,0,1,1,1,1,0,0,0,0,2,3,2,2,0,1,1,0,0},
};
#define SPALTEN_2025 53
const uint8_t DATA_2025[REIHEN][SPALTEN_2025] PROGMEM = {
  {0,1,1,1,1,1,1,1,1,0,1,0,1,1,1,1,0,1,1,1,1,1,1,0,0,0,1,1,1,1,0,0,1,1,2,1,0,0,0,1,2,1,1,0,0,0,0,0,1,0,0,2,1},
  {0,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,0,1,1,1,1,1,1,1,0,0,1,1,1,1,2,1,2,1,2,1,0,0,0,1,1,1,0,1,0,0,1,0,1,2,1,3,1},
  {0,1,0,1,1,0,0,0,1,0,0,0,1,1,0,0,1,1,1,0,0,1,1,1,0,0,0,1,0,1,1,0,1,2,1,1,0,0,0,0,1,1,0,0,0,1,0,1,1,1,1,1,1},
  {2,1,0,1,1,0,1,1,0,0,1,1,1,2,1,1,1,0,0,1,0,0,1,0,0,1,0,1,1,0,1,1,1,2,0,1,0,1,0,0,1,1,0,3,0,0,0,0,1,0,1,0,0},
  {2,1,2,0,0,1,1,1,1,0,1,0,1,1,0,0,0,1,0,0,1,1,0,0,0,0,0,2,1,1,1,1,1,1,0,0,1,0,0,0,1,1,0,2,1,0,1,0,1,0,0,0,0},
};

struct FreitextEintrag { const char* text; CRGB farbe; };
const FreitextEintrag FREITEXTE[] = {
  { "HERZLICHEN GLUECKWUNSCH",                                                              TEXT_FARBE },
  { "DR.-ING. ROEMER UND DANKE FUER: ",                                                          TEXT_FARBE },
  { "AIXLIB AIXCALIBUHA EBCPY BESMOD AGENTLIB AGENTLIB-MPC VCLIBPY MODELICAPYCI AIXWEATHER BESRULES!", TEXT_FARBE },
};
const int FREITEXT_ANZAHL = sizeof(FREITEXTE) / sizeof(FREITEXTE[0]);

struct Glyph { uint8_t cols[5]; };
const Glyph FONT[] = {
  {{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x17,0x00,0x00}},{{0x00,0x03,0x00,0x03,0x00}},
  {{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x00,0x00,0x00}},
  {{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x03,0x00,0x00}},{{0x00,0x0E,0x11,0x00,0x00}},
  {{0x00,0x00,0x11,0x0E,0x00}},{{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x04,0x0E,0x04,0x00}},
  {{0x00,0x00,0x18,0x08,0x00}},{{0x00,0x04,0x04,0x04,0x00}},{{0x00,0x00,0x18,0x18,0x00}},
  {{0x00,0x18,0x04,0x03,0x00}},{{0x0E,0x11,0x11,0x11,0x0E}},{{0x00,0x12,0x1F,0x10,0x00}},
  {{0x12,0x19,0x15,0x15,0x12}},{{0x0A,0x11,0x15,0x15,0x0A}},{{0x04,0x06,0x05,0x1F,0x04}},
  {{0x0F,0x15,0x15,0x15,0x09}},{{0x0E,0x15,0x15,0x15,0x08}},{{0x01,0x19,0x05,0x03,0x01}},
  {{0x0A,0x15,0x15,0x15,0x0A}},{{0x02,0x15,0x15,0x15,0x0E}},{{0x00,0x00,0x0A,0x00,0x00}},
  {{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x00,0x00,0x00}},
  {{0x00,0x00,0x00,0x00,0x00}},{{0x02,0x01,0x15,0x05,0x02}},{{0x00,0x00,0x00,0x00,0x00}},
  {{0x1E,0x05,0x05,0x05,0x1E}},{{0x1F,0x15,0x15,0x15,0x0A}},{{0x0E,0x11,0x11,0x11,0x0A}},
  {{0x1F,0x11,0x11,0x11,0x0E}},{{0x1F,0x15,0x15,0x15,0x11}},{{0x1F,0x05,0x05,0x05,0x01}},
  {{0x0E,0x11,0x15,0x15,0x1C}},{{0x1F,0x04,0x04,0x04,0x1F}},{{0x00,0x11,0x1F,0x11,0x00}},
  {{0x08,0x10,0x11,0x0F,0x00}},{{0x1F,0x04,0x0A,0x11,0x00}},{{0x1F,0x10,0x10,0x10,0x00}},
  {{0x1F,0x02,0x04,0x02,0x1F}},{{0x1F,0x02,0x04,0x08,0x1F}},{{0x0E,0x11,0x11,0x11,0x0E}},
  {{0x1F,0x05,0x05,0x05,0x02}},{{0x0E,0x11,0x19,0x11,0x2E}},{{0x1F,0x05,0x0D,0x15,0x02}},
  {{0x12,0x15,0x15,0x15,0x09}},{{0x01,0x01,0x1F,0x01,0x01}},{{0x0F,0x10,0x10,0x10,0x0F}},
  {{0x07,0x08,0x10,0x08,0x07}},{{0x1F,0x08,0x04,0x08,0x1F}},{{0x11,0x0A,0x04,0x0A,0x11}},
  {{0x01,0x02,0x1C,0x02,0x01}},{{0x19,0x15,0x15,0x13,0x11}},{{0x00,0x00,0x00,0x00,0x00}},
  {{0x00,0x00,0x00,0x00,0x00}},{{0x00,0x00,0x00,0x00,0x00}},
};

uint8_t zeichenSpalte(char c, int sp) {
  if (c == '\xDC' || c == '\xFC') c = 'U';
  if (c == '\xC4' || c == '\xE4') c = 'A';
  if (c == '\xD6' || c == '\xF6') c = 'O';
  c = toupper(c);
  int idx = (int)c - 32;
  if (idx < 0 || idx >= (int)(sizeof(FONT)/sizeof(FONT[0]))) return 0;
  if (sp < 0 || sp > 4) return 0;
  return FONT[idx].cols[sp];
}

#define GAP_SPALTEN 3
enum SegTyp { SEG_GAP, SEG_TEXT, SEG_MATRIX };
struct Segment { SegTyp typ; int breite; const char* text; CRGB textFarbe; const uint8_t* matData; int matCols; };
#define MAX_SEGMENTE 60
Segment band[MAX_SEGMENTE];
int bandSegAnzahl = 0, bandGesamtBreite = 0;

void bandSegHinzu(SegTyp typ, int breite, const char* text = nullptr, CRGB farbe = CRGB::Black, const uint8_t* data = nullptr, int cols = 0) {
  if (bandSegAnzahl >= MAX_SEGMENTE) return;
  band[bandSegAnzahl++] = { typ, breite, text, farbe, data, cols };
  bandGesamtBreite += breite;
}

void bandAufbauen() {
  bandSegAnzahl = 0; bandGesamtBreite = 0;
  bandSegHinzu(SEG_GAP, SPALTEN);
  struct JahrEintrag { const char* label; const uint8_t* data; int cols; };
  JahrEintrag jahre[] = {
    {"2016",(const uint8_t*)DATA_2016,SPALTEN_2016},
    {"2017",(const uint8_t*)DATA_2017,SPALTEN_2017},{"2018",(const uint8_t*)DATA_2018,SPALTEN_2018},
    {"2019",(const uint8_t*)DATA_2019,SPALTEN_2019},{"2020",(const uint8_t*)DATA_2020,SPALTEN_2020},
    {"2021",(const uint8_t*)DATA_2021,SPALTEN_2021},{"2022",(const uint8_t*)DATA_2022,SPALTEN_2022},
    {"2023",(const uint8_t*)DATA_2023,SPALTEN_2023},{"2024",(const uint8_t*)DATA_2024,SPALTEN_2024},
    {"2025",(const uint8_t*)DATA_2025,SPALTEN_2025},
  };
  for (int j = 0; j < 9; j++) {
    bandSegHinzu(SEG_TEXT, strlen(jahre[j].label)*6, jahre[j].label, TEXT_FARBE);
    bandSegHinzu(SEG_GAP, GAP_SPALTEN);
    bandSegHinzu(SEG_MATRIX, jahre[j].cols, nullptr, CRGB::Black, jahre[j].data, jahre[j].cols);
    bandSegHinzu(SEG_GAP, GAP_SPALTEN);
  }
  for (int i = 0; i < FREITEXT_ANZAHL; i++) {
    bandSegHinzu(SEG_TEXT, strlen(FREITEXTE[i].text)*6, FREITEXTE[i].text, FREITEXTE[i].farbe);
    bandSegHinzu(SEG_GAP, GAP_SPALTEN);
  }
  bandSegHinzu(SEG_GAP, SPALTEN);
}

CRGB bandFarbeAn(int bandPos, int reihe) {
  if (bandPos < 0 || bandPos >= bandGesamtBreite) return CRGB::Black;
  int offset = 0;
  for (int i = 0; i < bandSegAnzahl; i++) {
    int segEnde = offset + band[i].breite;
    if (bandPos < segEnde) {
      int lokPos = bandPos - offset;
      switch (band[i].typ) {
        case SEG_GAP: return CRGB::Black;
        case SEG_TEXT: {
          int zeichen = lokPos/6, zeichenSp = lokPos%6, labelLen = strlen(band[i].text);
          if (zeichen >= labelLen || zeichenSp == 5) return CRGB::Black;
          uint8_t bits = zeichenSpalte(band[i].text[zeichen], zeichenSp);
          return (bits & (1 << reihe)) ? band[i].textFarbe : CRGB::Black;
        }
        case SEG_MATRIX: {
          if (lokPos >= band[i].matCols) return CRGB::Black;
          uint8_t lvl = pgm_read_byte(band[i].matData + reihe * band[i].matCols + lokPos);
          return GITHUB[lvl];
        }
      }
    }
    offset = segEnde;
  }
  return CRGB::Black;
}

void codePlanAnimation() {
  Serial.println("CodePlan Animation gestartet!");
  const CRGB PETROL=CRGB(26,86,115), PETROL2=CRGB(0,140,180), WEISS=CRGB(200,220,220), GRUEN=CRGB(57,211,83);
  const char* text = "CODEPLAN";
  int textLen = strlen(text), total = SPALTEN + textLen*6 + SPALTEN;
  FastLED.setBrightness(HELLIGKEIT);

  // Phase 0: Aufmerksamkeits-Blinken
  const CRGB startBlink[] = {WEISS, PETROL2, GRUEN, WEISS, PETROL, WEISS, GRUEN, PETROL2};
  for (int i = 0; i < 8; i++) {
    FastLED.clear(); logoFarbe(startBlink[i]); FastLED.show(); delay(70);
    FastLED.clear(); logoAus(); FastLED.show(); delay(50);
  }

  for (int pos = 0; pos < total; pos++) {
    FastLED.clear();
    CRGB blinkF = ((pos/3)%4==0)?PETROL2:((pos/3)%4==1)?WEISS:((pos/3)%4==2)?GRUEN:PETROL;
    fill_solid(logoLeds, LOGO_LEDS, blinkF);
    for (int s = 0; s < SPALTEN; s++) {
      int tp=pos+s-SPALTEN, zeichen=tp/6, zeichenSp=tp%6;
      if (tp<0||zeichen>=textLen||zeichenSp==5) continue;
      uint8_t bits=zeichenSpalte(text[zeichen],zeichenSp);
      for (int r=0;r<REIHEN;r++) if (bits&(1<<r)) leds[ledIndex(r,s)]=CRGB(0,0,255);
    }
    FastLED.show(); delay(45);
  }
  const CRGB blinkFarben[]={PETROL,WEISS,GRUEN,PETROL2,WEISS};
  for (int runde=0;runde<8;runde++) {
    CRGB f=blinkFarben[runde%5]; FastLED.clear();
    for (int i=0;i<NUM_LEDS;i++) if (i%2==runde%2) leds[i]=f;
    logoFarbe(f); FastLED.show(); delay(80);
    FastLED.clear(); logoAus(); FastLED.show(); delay(60);
  }
  for (int welle=0;welle<3;welle++) {
    for (int s=0;s<SPALTEN+6;s++) {
      FastLED.clear();
      uint8_t lb=map(s,0,SPALTEN+6,30,HELLIGKEIT);
      for (int i=0;i<LOGO_LEDS;i++) logoLeds[i]=CRGB(26*lb/255,86*lb/255,115*lb/255);
      for (int sw=0;sw<SPALTEN;sw++) {
        int dist=sw-s;
        if (dist>=0&&dist<6) {
          CRGB farbe=(dist==0)?WEISS:(dist<=2)?PETROL2:(dist<=4)?PETROL:GRUEN;
          for (int r=0;r<REIHEN;r++) leds[ledIndex(r,sw)]=farbe;
        }
      }
      FastLED.show(); delay(30);
    }
  }
  for (int blink=0;blink<6;blink++) {
    logoFarbe((blink%2==0)?PETROL:GRUEN);
    for (int r=0;r<REIHEN;r++) { CRGB f=((r+blink)%2==0)?PETROL:GRUEN; for (int s=0;s<SPALTEN;s++) leds[ledIndex(r,s)]=f; }
    FastLED.show(); delay(150);
  }
  for (int h=0;h<=HELLIGKEIT;h+=4) {
    FastLED.clear(); CRGB f=CRGB(h*26/HELLIGKEIT,h*86/HELLIGKEIT,h*115/HELLIGKEIT);
    for (int i=0;i<NUM_LEDS;i+=2) leds[i]=f;
    logoFarbe(f); FastLED.show(); delay(8);
  }
  CRGB abschluss=CRGB(60,180,220); FastLED.clear();
  for (int i=0;i<NUM_LEDS;i+=2) leds[i]=abschluss;
  logoFarbe(abschluss); FastLED.show(); delay(400);
  for (int h=HELLIGKEIT;h>=0;h-=4) { FastLED.setBrightness(h); FastLED.show(); delay(8); }
  FastLED.setBrightness(HELLIGKEIT);
  for (int pos=0;pos<total;pos++) {
    FastLED.clear();
    CRGB blinkF = ((pos/3)%4==0)?PETROL2:((pos/3)%4==1)?WEISS:((pos/3)%4==2)?GRUEN:PETROL;
    fill_solid(logoLeds,LOGO_LEDS,blinkF);
    for (int s=0;s<SPALTEN;s++) {
      int tp=pos+s-SPALTEN,zeichen=tp/6,zeichenSp=tp%6;
      if (tp<0||zeichen>=textLen||zeichenSp==5) continue;
      uint8_t bits=zeichenSpalte(text[zeichen],zeichenSp);
      for (int r=0;r<REIHEN;r++) if (bits&(1<<r)) leds[ledIndex(r,s)]=CRGB(0,0,255);
    }
    FastLED.show(); delay(45);
  }
  FastLED.clear(); FastLED.show(); logoGlow();
  Serial.println("CodePlan Animation beendet.");
}

void modelicaAnimation() {
  Serial.println("Modelica Check gestartet...");
  FastLED.setBrightness(HELLIGKEIT);
  const CRGB DYMOLA_BLAU=CRGB(0,40,150);
  const char* ladeText="CHECKING MODEL";
  int ladeLen=strlen(ladeText), ladeTotal=SPALTEN+ladeLen*6+SPALTEN;
  for (int pos=0;pos<ladeTotal;pos++) {
    FastLED.clear();
    uint8_t puls=(pos%20<10)?map(pos%20,0,10,40,200):map(pos%20,10,20,200,40);
    fill_solid(logoLeds,LOGO_LEDS,CRGB(0,puls/4,puls));
    for (int s=0;s<SPALTEN;s++) {
      int tp=pos+s-SPALTEN,zeichen=tp/6,zeichenSp=tp%6;
      if (tp<0||zeichen>=ladeLen||zeichenSp==5) continue;
      uint8_t bits=zeichenSpalte(ladeText[zeichen],zeichenSp);
      for (int r=0;r<REIHEN;r++) if (bits&(1<<r)) leds[ledIndex(r,s)]=DYMOLA_BLAU;
    }
    FastLED.show(); delay(50);
  }
  for (int i=0;i<6;i++) {
    fill_solid(leds,NUM_LEDS,DYMOLA_BLAU);
    fill_solid(logoLeds,LOGO_LEDS,DYMOLA_BLAU);
    FastLED.show(); delay(120); FastLED.clear(); FastLED.show(); delay(80);
  }
  bool erfolg=(random(2)==0);
  if (erfolg) {
    const char* msg="CHECK SUCCESSFUL"; int msgLen=strlen(msg), total=SPALTEN+msgLen*6+SPALTEN;
    for (int pos=0;pos<total;pos++) {
      FastLED.clear(); fill_solid(logoLeds,LOGO_LEDS,CRGB(0,180,0));
      for (int s=0;s<SPALTEN;s++) {
        int tp=pos+s-SPALTEN,zeichen=tp/6,zeichenSp=tp%6;
        if (tp<0||zeichen>=msgLen||zeichenSp==5) { for (int r=0;r<REIHEN;r++) leds[ledIndex(r,s)]=CRGB(0,20,0); continue; }
        uint8_t bits=zeichenSpalte(msg[zeichen],zeichenSp);
        for (int r=0;r<REIHEN;r++) leds[ledIndex(r,s)]=(bits&(1<<r))?CRGB(100,255,100):CRGB(0,30,0);
      }
      FastLED.show(); delay(55);
    }
    for (int i=0;i<3;i++) { fill_solid(leds,NUM_LEDS,CRGB(0,200,0)); fill_solid(logoLeds,LOGO_LEDS,CRGB(0,255,0)); FastLED.show(); delay(200); FastLED.clear(); FastLED.show(); delay(100); }
  } else {
    for (int i=0;i<5;i++) { fill_solid(leds,NUM_LEDS,CRGB(255,0,0)); fill_solid(logoLeds,LOGO_LEDS,CRGB(255,0,0)); FastLED.show(); delay(80); FastLED.clear(); FastLED.show(); delay(60); }
    const char* msg="STRUCTURALLY SINGULAR"; int msgLen=strlen(msg), total=SPALTEN+msgLen*6+SPALTEN;
    for (int pos=0;pos<total;pos++) {
      FastLED.clear(); fill_solid(logoLeds,LOGO_LEDS,CRGB(200,0,0));
      for (int s=0;s<SPALTEN;s++) {
        int tp=pos+s-SPALTEN,zeichen=tp/6,zeichenSp=tp%6;
        if (tp<0||zeichen>=msgLen||zeichenSp==5) { for (int r=0;r<REIHEN;r++) leds[ledIndex(r,s)]=CRGB(25,0,0); continue; }
        uint8_t bits=zeichenSpalte(msg[zeichen],zeichenSp);
        for (int r=0;r<REIHEN;r++) leds[ledIndex(r,s)]=(bits&(1<<r))?CRGB(255,60,60):CRGB(30,0,0);
      }
      FastLED.show(); delay(55);
    }
    fill_solid(leds,NUM_LEDS,CRGB(180,0,0)); fill_solid(logoLeds,LOGO_LEDS,CRGB(180,0,0)); FastLED.show(); delay(300);
  }
  for (int h=HELLIGKEIT;h>=0;h-=6) { FastLED.setBrightness(h); FastLED.show(); delay(6); }
  FastLED.setBrightness(HELLIGKEIT); FastLED.clear();
  logoGlow();
  Serial.println("Modelica Animation beendet.");
}

bool tasterGedrueckt() {
  if (digitalRead(TASTER_PIN)==HIGH) return false;
  delay(20); if (digitalRead(TASTER_PIN)==HIGH) return false;
  unsigned long start=millis();
  while (digitalRead(TASTER_PIN)==LOW) { delay(10); if (millis()-start>3000) return false; }
  delay(20); return true;
}

volatile bool triggerAnimation=false, triggerGesendet=false;
unsigned long triggerZeit=0, letzteAnimation=0;

BLEScan* pScan=nullptr; BLEAddress* peerAddress=nullptr;
bool hutWarNah=false;
unsigned long letztesSehen=0;
#define GETRENNT_TIMEOUT  20000

class ScanCallback : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) {
    String name = device.getName().c_str();
    if (name.startsWith("CodePlan")) {
      Serial.printf("Gefunden: %s RSSI: %d hatService: %d\n",
                    name.c_str(), device.getRSSI(), device.haveServiceUUID() ? 1 : 0);
    }
    if (!device.haveServiceUUID()) return;
    if (!device.isAdvertisingService(BLEUUID(SERVICE_UUID))) return;
    int rssi=device.getRSSI();
    letztesSehen=millis();
    if (rssi < RSSI_WEIT && hutWarNah) {
      hutWarNah = false; letzteAnimation = 0;
      Serial.printf(">>> WEIT: RSSI %d dBm — bereit für nächste Annäherung\n", rssi);
    }
    if (rssi>RSSI_SCHWELLE && !hutWarNah && !triggerGesendet && !triggerAnimation
        && millis()-letzteAnimation>PROXIMITY_COOLDOWN) {
      Serial.printf(">>> NAH: RSSI %d dBm — sende Trigger!\n",rssi);
      peerAddress=new BLEAddress(device.getAddress());
      triggerGesendet=true; hutWarNah=true;
    }
  }
};

void sendeTrigger(BLEAddress addr) {
  BLEClient* client=BLEDevice::createClient();
  bool erfolg=false;
  if (client->connect(addr)) {
    BLERemoteService* service=client->getService(SERVICE_UUID);
    if (service) {
      BLERemoteCharacteristic* ch=service->getCharacteristic(TRIGGER_CHAR_UUID);
      if (ch&&ch->canWrite()) {
        ch->writeValue("TRIGGER",false);
        Serial.println("Trigger gesendet!");
        erfolg=true;
      }
    }
    client->disconnect();
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  if (erfolg) {
    letztesSehen=millis(); triggerZeit=millis();
    triggerAnimation=true; letzteAnimation=millis();
  }
}

void bleSetup() {
  BLEDevice::init(BLE_DEVICE_NAME);
  pScan=BLEDevice::getScan();
  pScan->setAdvertisedDeviceCallbacks(new ScanCallback(),true);
  pScan->setActiveScan(true); pScan->setInterval(100); pScan->setWindow(99);
  xTaskCreate([](void*) {
    while (true) {
      if (!triggerAnimation && !triggerGesendet) {
        bool animationAktiv = letzteAnimation > 0 && millis() - letzteAnimation < PROXIMITY_COOLDOWN;
        if (!animationAktiv) { pScan->start(2, false); pScan->stop(); }
      }
      if (triggerGesendet && peerAddress) {
        sendeTrigger(*peerAddress);
        delete peerAddress; peerAddress=nullptr; triggerGesendet=false;
      }
      vTaskDelay(pdMS_TO_TICKS(2000));
    }
  },"BLEScan",4096,nullptr,1,nullptr);
  Serial.printf("BLE Scanner aktiv — Schwelle: %d dBm\n",RSSI_SCHWELLE);
}

void setup() {
  FastLED.addLeds<WS2812B,LED_PIN,GRB>(leds,NUM_LEDS);
  FastLED.addLeds<WS2812B,LOGO_PIN,GRB>(logoLeds,LOGO_LEDS);
  FastLED.setBrightness(HELLIGKEIT); FastLED.clear(); FastLED.show();
  pinMode(SCHALTER_PIN,INPUT_PULLUP); pinMode(TASTER_PIN,INPUT_PULLUP); pinMode(MODELICA_PIN,INPUT_PULLUP);
  Serial.begin(115200);
  fill_solid(leds,NUM_LEDS,CRGB::Red); FastLED.show(); delay(800); FastLED.clear(); FastLED.show(); delay(200);
  fill_solid(logoLeds,LOGO_LEDS,CRGB::Red); FastLED.show(); delay(800);
  fill_solid(logoLeds,LOGO_LEDS,CRGB::Black); FastLED.show(); delay(200);
  Serial.println("Kontinuierliches Band bereit!");
  bandAufbauen();
  Serial.printf("Band: %d Segmente, %d Spalten gesamt\n",bandSegAnzahl,bandGesamtBreite);
  bleSetup(); logoGlow(); Serial.println("Logo-LEDs aktiv.");
}

void loop() {
  if (digitalRead(SCHALTER_PIN)==LOW) {
    static unsigned long letztesMeldung=0;
    if (millis()-letztesMeldung>2000) { Serial.println("Schalter AUS"); letztesMeldung=millis(); }
    FastLED.clear(); fill_solid(logoLeds,LOGO_LEDS,CRGB::Black);
    FastLED.show(); delay(50); return;
  }
  if (tasterGedrueckt()) { letzteAnimation=millis(); codePlanAnimation(); return; }
  if (digitalRead(MODELICA_PIN)==LOW) {
    delay(20); if (digitalRead(MODELICA_PIN)==LOW) {
      unsigned long start=millis();
      while (digitalRead(MODELICA_PIN)==LOW) { delay(10); if (millis()-start>3000) break; }
      delay(20); modelicaAnimation(); return;
    }
  }
  if (hutWarNah&&letztesSehen>0&&millis()-letztesSehen>GETRENNT_TIMEOUT) {
    hutWarNah=false; letzteAnimation=0;
    Serial.println(">>> Hüte getrennt — Proximity wieder bereit!");
  }
  if (triggerAnimation && millis()-triggerZeit >= SYNC_DELAY_MS) {
    triggerAnimation=false; codePlanAnimation(); return;
  }
  if (millis()-letzteAnimation>PROXIMITY_COOLDOWN) {
    if (triggerAnimation) { triggerAnimation=false; letzteAnimation=millis(); codePlanAnimation(); return; }
  }
  static int bandPos=0;
  FastLED.clear();
  for (int s=0;s<SPALTEN;s++) { int bp=bandPos+s; for (int r=0;r<REIHEN;r++) leds[ledIndex(r,s)]=bandFarbeAn(bp,r); }
  logoGlow();
  FastLED.show(); delay(SCROLL_MS);
  bandPos++; if (bandPos>=bandGesamtBreite) bandPos=0;
}