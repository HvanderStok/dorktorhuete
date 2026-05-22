// ============================================================
//  Hut 2 — Das Heimkino
//  BLE: NUR EMPFÄNGER — kein Scan, kein Senden
// ============================================================

#include <Arduino.h>
#include <FastLED.h>
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Adafruit_ST7735.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <DFRobotDFPlayerMini.h>
#include <SoftwareSerial.h>

#define DISP_BLACK     ST7735_BLACK
#define DISP_WHITE     ST7735_WHITE
#define DISP_CYAN      ST7735_CYAN
#define DISP_RED       ST7735_RED
#define DISP_DARKGREY  0x4208
#define DISP_GREEN     0x07E0

#define LED_PIN        16
#define LOGO_PIN       26
#define CODEPLAN_PIN   27
#define HEIMKINO_PIN   25
#define TFT_CS    5
#define TFT_RST   4
#define TFT_DC    2
#define SD_CS     15

#define PCA_VORHANG_KANAL   0
#define PCA_VORHANG2_KANAL  1
#define PCA_LEGO1_KANAL     2
#define PCA_LEGO2_KANAL     3
#define PCA_LEGO3_KANAL     4
#define PCA_LEGO4_KANAL     5
#define PCA_I2C_ADRESSE     0x40
#define VORHANG_AUF   105
#define VORHANG_ZU    80
#define VORHANG_SPEED 20
#define PCA_SERVOMIN  105
#define PCA_SERVOMAX  505

// ── Lego Finetuning ───────────────────────────────────────────
#define LEGO1_OBEN    20
#define LEGO1_UNTEN   140
#define LEGO2_OBEN    10
#define LEGO2_UNTEN   120
#define LEGO3_OBEN    90
#define LEGO3_UNTEN   180
#define LEGO4_OBEN    10
#define LEGO4_UNTEN   130

// ── DFPlayer Mini ─────────────────────────────────────────────
#define ESP32_TX_PIN  33
#define ESP32_RX_PIN  17
#define TRACK_LOEWE   1
#define TRACK_2       2
#define TRACK_CP      3
#define VOL_LOEWE     20
#define VOL_TRACK_2   20
#define VOL_CP        30

// ── Musik-Taster ──────────────────────────────────────────────
#define MUSIK_PIN          32
#define MUSIK_TRACK_VON    3
#define MUSIK_TRACK_BIS    22
#define VOL_MUSIK          25

// ── Konzert-LED Timing ────────────────────────────────────────
#define KONZERT_WECHSEL_MS  400

// ── Diashow Konfiguration ─────────────────────────────────────
#define DIASHOW_ANZAHL        45
#define DIASHOW_PAUSE_NORMAL  8000
#define DIASHOW_PAUSE_KINO    6000
#define KINO_DIASHOW_DAUER    60000
#define ABSPANN_BILD          "/ABSPANN.BMP"
#define MGM_BILD              "/MGM.BMP"
#define LEGO_UNTEN_ZEIT    3000
#define LEGO_OBEN_PAUSE    1500

#define HEIMKINO_LEDS  27
#define KONZERT_LEDS   18
#define HELLIGKEIT     80

// ── Zimmerlampe: LEDs 13, 14, 15 mitten im Kino-Streifen ─────
#define LAMPE_VON   13
#define LAMPE_BIS   15
#define LAMPE_GELB  CRGB(255, 180, 30)
#define KINO_AMBIENT   CRGB(15, 5, 0)
#define LOGO_NORMAL    CRGB(0, 0, 100)

#define BLE_DEVICE_NAME    "CodePlan-Hat2"
#define SERVICE_UUID       "12ab34cd-56ef-7890-abcd-ef1234567890"
#define TRIGGER_CHAR_UUID  "ab12cd34-ef56-7890-1234-567890abcdef"

CRGB kinoLeds[HEIMKINO_LEDS];
CRGB konzertLeds[KONZERT_LEDS];

#define logoLeds konzertLeds
#define LOGO_LEDS KONZERT_LEDS

const CRGB PETROL    = CRGB(26,  86, 115);
const CRGB PETROL2   = CRGB(0,  140, 180);
const CRGB WEISS     = CRGB(200, 220, 220);
const CRGB GRUEN     = CRGB(57,  211,  83);
const CRGB KINO_WARM = CRGB(180,  80,  10);
const CRGB KINO_BLAU = CRGB(10,   20, 120);

const CRGB KONZERT_FARBEN[] = {
  CRGB(255,   0,   0), CRGB(255, 100,   0), CRGB(255, 255,   0),
  CRGB(  0, 255,   0), CRGB(  0, 200, 255), CRGB(  0,   0, 255),
  CRGB(150,   0, 255), CRGB(255,   0, 150),
};
#define KONZERT_FARBEN_ANZAHL 8

Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(PCA_I2C_ADRESSE);
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
bool sdVerfuegbar = false;

void setLampe(CRGB farbe) {
  for (int i = LAMPE_VON; i <= LAMPE_BIS; i++) kinoLeds[i] = farbe;
}

// ── DFPlayer ──────────────────────────────────────────────────
SoftwareSerial dfSerial(ESP32_RX_PIN, ESP32_TX_PIN);
DFRobotDFPlayerMini dfPlayer;
bool dfVerfuegbar = false;
bool musikLaeuft = false;

void dfSpiele(int track, int lautstaerke = -1) {
  if (!dfVerfuegbar) return;
  if (lautstaerke >= 0) dfPlayer.volume(lautstaerke);
  dfPlayer.play(track);
  Serial.printf("DFPlayer: Track %d, Lautstärke %d\n", track, lautstaerke);
}

void dfStop() {
  if (!dfVerfuegbar) return;
  dfPlayer.stop();
  musikLaeuft = false;
  Serial.println("DFPlayer: gestoppt.");
}

// ── BLE ───────────────────────────────────────────────────────
volatile bool triggerEmpfangen = false;
BLEAdvertising* pAdvertising = nullptr;

class TriggerCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    std::string val = pChar->getValue();
    if (val == "TRIGGER") {
      Serial.println(">>> TRIGGER empfangen — starte Animation!");
      triggerEmpfangen = true;
    }
  }
};

class ServerCallback : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) { Serial.println("BLE Client verbunden."); }
  void onDisconnect(BLEServer* pServer) {
    Serial.println("BLE Client getrennt — Advertising neu starten.");
    delay(100);
    if (pAdvertising) pAdvertising->start();
  }
};

void bleSetup() {
  BLEDevice::init(BLE_DEVICE_NAME);
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallback());
  BLEService* service = server->createService(SERVICE_UUID);
  BLECharacteristic* ch = service->createCharacteristic(
    TRIGGER_CHAR_UUID, BLECharacteristic::PROPERTY_WRITE);
  ch->setCallbacks(new TriggerCallback());
  service->start();
  pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();
  Serial.println("BLE Server aktiv — warte auf Trigger von Hut 1.");
}

// ── Servo Hilfsfunktionen ─────────────────────────────────────
int winkelZuPuls(int winkel) { return map(winkel, 0, 180, PCA_SERVOMIN, PCA_SERVOMAX); }

void servoFahre(int kanal, int von, int bis, int ms = 10) {
  if (von < bis) for (int p = von; p <= bis; p++) { pca.setPWM(kanal, 0, winkelZuPuls(p)); delay(ms); }
  else           for (int p = von; p >= bis; p--) { pca.setPWM(kanal, 0, winkelZuPuls(p)); delay(ms); }
}

void vorhangAuf() {
  servoFahre(PCA_VORHANG_KANAL,  VORHANG_ZU, VORHANG_AUF, VORHANG_SPEED);
  servoFahre(PCA_VORHANG2_KANAL, VORHANG_ZU, VORHANG_AUF, VORHANG_SPEED);
}

void vorhangZu() {
  servoFahre(PCA_VORHANG_KANAL,  VORHANG_AUF, VORHANG_ZU, VORHANG_SPEED);
  servoFahre(PCA_VORHANG2_KANAL, VORHANG_AUF, VORHANG_ZU, VORHANG_SPEED);
}

void legoHoch(int f) {
  const int kanaele[] = {PCA_LEGO1_KANAL,PCA_LEGO2_KANAL,PCA_LEGO3_KANAL,PCA_LEGO4_KANAL};
  const int oben[]    = {LEGO1_OBEN,LEGO2_OBEN,LEGO3_OBEN,LEGO4_OBEN};
  const int unten[]   = {LEGO1_UNTEN,LEGO2_UNTEN,LEGO3_UNTEN,LEGO4_UNTEN};
  if (f<1||f>4) return;
  servoFahre(kanaele[f-1], unten[f-1], oben[f-1], 8);
}

void legoRunter(int f) {
  const int kanaele[] = {PCA_LEGO1_KANAL,PCA_LEGO2_KANAL,PCA_LEGO3_KANAL,PCA_LEGO4_KANAL};
  const int oben[]    = {LEGO1_OBEN,LEGO2_OBEN,LEGO3_OBEN,LEGO4_OBEN};
  const int unten[]   = {LEGO1_UNTEN,LEGO2_UNTEN,LEGO3_UNTEN,LEGO4_UNTEN};
  if (f<1||f>4) return;
  servoFahre(kanaele[f-1], oben[f-1], unten[f-1], 8);
}

void logoGlow() { fill_solid(konzertLeds, KONZERT_LEDS, LOGO_NORMAL); FastLED.show(); }
void logoFarbe(CRGB f) { fill_solid(konzertLeds, KONZERT_LEDS, f); FastLED.show(); }

void kinoNotausgang() {
  fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
  for (int i = 0; i < HEIMKINO_LEDS; i += 3) kinoLeds[i] = CRGB(80, 0, 0);
  setLampe(CRGB(15, 8, 0));
  fill_solid(konzertLeds, KONZERT_LEDS, CRGB(60, 0, 0));
  FastLED.setBrightness(40); FastLED.show();
}

void kinoNormal() {
  for (int i = 0; i < HEIMKINO_LEDS; i++) {
    if (i >= LAMPE_VON && i <= LAMPE_BIS) kinoLeds[i] = LAMPE_GELB;
    else kinoLeds[i] = KINO_AMBIENT;
  }
  FastLED.show();
}

void konzertSchritt() {
  if (!musikLaeuft) return;
  static unsigned long letzterWechsel = 0;
  static int farbIndex = 0;
  static int muster = 0;
  if (millis() - letzterWechsel < KONZERT_WECHSEL_MS) return;
  letzterWechsel = millis();
  CRGB f1 = KONZERT_FARBEN[farbIndex % KONZERT_FARBEN_ANZAHL];
  CRGB f2 = KONZERT_FARBEN[(farbIndex + 3) % KONZERT_FARBEN_ANZAHL];
  switch (muster) {
    case 0: fill_solid(konzertLeds, KONZERT_LEDS, f1); break;
    case 1: for (int i=0;i<KONZERT_LEDS;i++) konzertLeds[i]=(i%2==0)?f1:f2; break;
    case 2: for (int i=0;i<KONZERT_LEDS;i++) konzertLeds[i]=(i<KONZERT_LEDS/2)?f1:f2; break;
  }
  FastLED.show();
  farbIndex++;
  if (farbIndex % 3 == 0) muster = (muster + 1) % 3;
}

void zeigeBMP(const char* dateiname) {
  if (!sdVerfuegbar) { tft.fillScreen(DISP_BLACK); return; }
  File bmp = SD.open(dateiname);
  if (!bmp) { tft.fillScreen(DISP_BLACK); return; }
  if (bmp.read() != 'B' || bmp.read() != 'M') { bmp.close(); return; }
  bmp.seek(10); uint32_t pixelOffset = 0; bmp.read((uint8_t*)&pixelOffset, 4);
  bmp.seek(18); int32_t bmpBreite = 0, bmpHoehe = 0;
  bmp.read((uint8_t*)&bmpBreite, 4); bmp.read((uint8_t*)&bmpHoehe, 4);
  int hoehe = abs(bmpHoehe);
  int rowSize = (bmpBreite * 3 + 3) & ~3;
  // Puffer ist 160*3+4 = 484 Bytes — niemals mehr lesen!
  static uint8_t rowBuf[160 * 3 + 4];
  int leseBreite = min(rowSize, (int)sizeof(rowBuf));
  int maxBreite  = min((int)bmpBreite, 158);
  int offsetX = max(0, (158 - bmpBreite) / 2);
  int offsetY = max(0, (128 - hoehe) / 2);
  tft.fillScreen(DISP_BLACK);
  for (int y = hoehe - 1; y >= 0; y--) {
    bmp.seek(pixelOffset + y * rowSize);
    bmp.read(rowBuf, leseBreite);  // maximal Puffergröße lesen
    int dispY = offsetY + (hoehe - 1 - y);
    for (int x = 0; x < maxBreite; x++) {
      uint8_t b=rowBuf[x*3], g=rowBuf[x*3+1], r=rowBuf[x*3+2];
      tft.drawPixel(offsetX + x, dispY, ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3));
    }
  }
  bmp.close();
}

void displayAus() { tft.fillScreen(DISP_BLACK); }

void codePlanAnimation();
void heimkinoAnimation();

int legoZustand = 0;
int legoAktuelleFigur = 1;
unsigned long legoZeitstempel = 0;

void legoSchritt() {
  switch (legoZustand) {
    case 0:
      legoRunter(legoAktuelleFigur);
      legoZeitstempel = millis(); legoZustand = 2; break;
    case 2:
      if (millis() - legoZeitstempel >= LEGO_UNTEN_ZEIT) {
        legoHoch(legoAktuelleFigur);
        legoZeitstempel = millis(); legoZustand = 4;
      } break;
    case 4:
      if (millis() - legoZeitstempel >= LEGO_OBEN_PAUSE) {
        if (++legoAktuelleFigur > 4) legoAktuelleFigur = 1;
        legoZustand = 0;
      } break;
  }
}

void codePlanAnimation() {
  Serial.println("CodePlan Animation gestartet!");
  FastLED.setBrightness(HELLIGKEIT);
  if (musikLaeuft) { dfStop(); }
  dfSpiele(TRACK_CP,VOL_CP);
  const CRGB startBlink[] = {WEISS, PETROL2, GRUEN, WEISS, PETROL, WEISS, GRUEN, PETROL2};
  for (int i = 0; i < 8; i++) {
    fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
    fill_solid(konzertLeds, KONZERT_LEDS, startBlink[i]);
    FastLED.show(); delay(70);
    fill_solid(konzertLeds, KONZERT_LEDS, CRGB::Black);
    FastLED.show(); delay(50);
  }
  if (sdVerfuegbar) {
    fill_solid(kinoLeds, HEIMKINO_LEDS, PETROL2);
    fill_solid(konzertLeds, KONZERT_LEDS, WEISS); FastLED.show();
    zeigeBMP("/CODEPLAN.BMP");
  }
  int mitte = HEIMKINO_LEDS / 2;
  for (int durchlauf = 0; durchlauf < 3; durchlauf++) {
    for (int s = 0; s <= mitte; s++) {
      fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
      CRGB f = (durchlauf==0)?PETROL2:(durchlauf==1)?GRUEN:WEISS;
      kinoLeds[s]=f; kinoLeds[HEIMKINO_LEDS-1-s]=f;
      CRGB blinkF=((s/2)%4==0)?PETROL2:((s/2)%4==1)?WEISS:((s/2)%4==2)?GRUEN:PETROL;
      fill_solid(konzertLeds, KONZERT_LEDS, blinkF); FastLED.show(); delay(45);
    }
  }
  const CRGB blinkFarben[] = {PETROL, WEISS, GRUEN, PETROL2, WEISS};
  for (int runde = 0; runde < 14; runde++) {
    CRGB f = blinkFarben[runde%5];
    fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
    fill_solid(konzertLeds, KONZERT_LEDS, CRGB::Black);
    for (int i=0; i<HEIMKINO_LEDS; i++) if (i%2==runde%2) kinoLeds[i]=f;
    setLampe(f);
    fill_solid(konzertLeds, KONZERT_LEDS, f); FastLED.show(); delay(80);
    fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
    fill_solid(konzertLeds, KONZERT_LEDS, CRGB::Black); FastLED.show(); delay(60);
  }
  for (int welle=0; welle<6; welle++) {
    for (int s=0; s<HEIMKINO_LEDS+6; s++) {
      fill_solid(kinoLeds, HEIMKINO_LEDS, CRGB::Black);
      fill_solid(konzertLeds, KONZERT_LEDS, CRGB::Black);
      for (int i=0; i<HEIMKINO_LEDS; i++) {
        int dist=i-s;
        if (dist>=0&&dist<6) {
          CRGB f=(dist==0)?WEISS:(dist<=2)?PETROL2:(dist<=4)?PETROL:GRUEN;
          kinoLeds[i]=f; if (i<KONZERT_LEDS) konzertLeds[i]=f;
        }
      }
      FastLED.show(); delay(30);
    }
  }
  const CRGB phaseFarben[] = {PETROL, GRUEN, PETROL2, GRUEN, WEISS, PETROL};
  for (int p=0; p<6; p++) {
    fill_solid(kinoLeds, HEIMKINO_LEDS, phaseFarben[p]);
    fill_solid(konzertLeds, KONZERT_LEDS, phaseFarben[(p+2)%6]);
    FastLED.show(); delay(200);
  }
  for (int puls=0; puls<5; puls++) {
    for (int h=0; h<=HELLIGKEIT; h+=4) {
      fill_solid(kinoLeds,HEIMKINO_LEDS,CRGB(h*26/HELLIGKEIT,h*86/HELLIGKEIT,h*115/HELLIGKEIT));
      CRGB blinkF=((h/8)%4==0)?WEISS:((h/8)%4==1)?GRUEN:((h/8)%4==2)?PETROL2:PETROL;
      fill_solid(konzertLeds,KONZERT_LEDS,blinkF); FastLED.show(); delay(15);
    }
    for (int h=HELLIGKEIT; h>=0; h-=4) {
      fill_solid(kinoLeds,HEIMKINO_LEDS,CRGB(h*26/HELLIGKEIT,h*86/HELLIGKEIT,h*115/HELLIGKEIT));
      CRGB blinkF=((h/8)%4==0)?PETROL:((h/8)%4==1)?WEISS:((h/8)%4==2)?GRUEN:PETROL2;
      fill_solid(konzertLeds,KONZERT_LEDS,blinkF); FastLED.show(); delay(15);
    }
  }
  for (int h=0; h<=HELLIGKEIT; h+=4) {
    fill_solid(kinoLeds,HEIMKINO_LEDS,CRGB(h*26/HELLIGKEIT,h*86/HELLIGKEIT,h*115/HELLIGKEIT));
    fill_solid(konzertLeds,KONZERT_LEDS,CRGB(h*60/HELLIGKEIT,h*200/HELLIGKEIT,h*255/HELLIGKEIT));
    FastLED.show(); delay(8);
  }
  delay(500);
  for (int h=HELLIGKEIT; h>=0; h-=4) { FastLED.setBrightness(h); FastLED.show(); delay(8); }
  FastLED.setBrightness(HELLIGKEIT);
  kinoNormal(); logoGlow(); FastLED.show();
  delay(500); displayAus();
  Serial.println("CodePlan Animation beendet.");
}

bool tasterGedrueckt(int pin) {
  if (digitalRead(pin)==HIGH) return false;
  delay(20); if (digitalRead(pin)==HIGH) return false;
  unsigned long s=millis();
  while (digitalRead(pin)==LOW) { delay(10); if (millis()-s>3000) return false; }
  delay(20); return true;
}

void setup() {
  Serial.begin(115200);
  FastLED.addLeds<WS2812B,LED_PIN,GRB>(kinoLeds,HEIMKINO_LEDS);
  FastLED.addLeds<WS2812B,LOGO_PIN,GRB>(konzertLeds,KONZERT_LEDS);
  FastLED.setBrightness(HELLIGKEIT); FastLED.clear(); FastLED.show();
  Serial.println("LED Selbsttest...");
  fill_solid(kinoLeds,HEIMKINO_LEDS,CRGB::Red);
  fill_solid(konzertLeds,KONZERT_LEDS,CRGB::Blue);
  FastLED.show(); delay(800); FastLED.clear(); FastLED.show();
  Serial.printf("Kino-LEDs: %d auf GPIO %d\n",HEIMKINO_LEDS,LED_PIN);
  Serial.printf("Konzert-LEDs: %d auf GPIO %d\n",KONZERT_LEDS,LOGO_PIN);
  Serial.printf("Taster — CodePlan: GPIO%d=%d  Heimkino: GPIO%d=%d  Musik: GPIO%d=%d\n",
    CODEPLAN_PIN, digitalRead(CODEPLAN_PIN),
    HEIMKINO_PIN,  digitalRead(HEIMKINO_PIN),
    MUSIK_PIN,     digitalRead(MUSIK_PIN));
  pinMode(CODEPLAN_PIN,INPUT_PULLUP);
  pinMode(HEIMKINO_PIN,INPUT_PULLUP);
  pinMode(MUSIK_PIN,INPUT_PULLUP);
  Wire.begin();
  pca.begin(); pca.setOscillatorFrequency(27000000); pca.setPWMFreq(50);
  pca.setPWM(PCA_VORHANG_KANAL,0,winkelZuPuls(VORHANG_AUF));
  pca.setPWM(PCA_VORHANG2_KANAL,0,winkelZuPuls(VORHANG_AUF));
  pca.setPWM(PCA_LEGO1_KANAL,0,winkelZuPuls(LEGO1_OBEN));
  pca.setPWM(PCA_LEGO2_KANAL,0,winkelZuPuls(LEGO2_OBEN));
  pca.setPWM(PCA_LEGO3_KANAL,0,winkelZuPuls(LEGO3_OBEN));
  pca.setPWM(PCA_LEGO4_KANAL,0,winkelZuPuls(LEGO4_OBEN));
  Serial.println("PCA9685 bereit.");
  SPI.begin(18, 19, 23, 5); delay(100);
  tft.initR(INITR_BLACKTAB); tft.setRotation(1);
  tft.fillScreen(DISP_BLACK);
  Serial.println("Display bereit.");
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH); delay(200);
  if (SD.begin(SD_CS, SPI, 16000000)) {
    sdVerfuegbar=true; Serial.println("SD-Karte bereit.");
  } else {
    Serial.println("SD-Karte nicht gefunden."); delay(500);
    if (SD.begin(SD_CS, SPI, 16000000))
      { sdVerfuegbar=true; Serial.println("SD-Karte beim 2. Versuch bereit."); }
  }
  bleSetup();
  dfSerial.begin(9600); delay(1000);
  if (dfPlayer.begin(dfSerial)) {
    dfVerfuegbar = true; dfPlayer.volume(25); Serial.println("DFPlayer bereit.");
  } else {
    Serial.println("DFPlayer Versuch 2..."); delay(1000);
    if (dfPlayer.begin(dfSerial)) {
      dfVerfuegbar = true; dfPlayer.volume(25); Serial.println("DFPlayer bereit (2. Versuch).");
    } else Serial.println("DFPlayer nicht gefunden — weiter ohne Audio.");
  }
  logoGlow();
  // DFPlayer-Puffer leeren — Initialisierungsdaten wegwerfen
  delay(500);
  while (dfSerial.available()) dfSerial.read();
  Serial.println("Hut 2 — Heimkino bereit!");
}

int diashowReihenfolge[DIASHOW_ANZAHL];
int diashowIndex = 0;

void diashowMischen() {
  for (int i=0; i<DIASHOW_ANZAHL; i++) diashowReihenfolge[i]=i+1;
  for (int i=DIASHOW_ANZAHL-1; i>0; i--) {
    int j=random(i+1), tmp=diashowReihenfolge[i];
    diashowReihenfolge[i]=diashowReihenfolge[j]; diashowReihenfolge[j]=tmp;
  }
  diashowIndex=0; Serial.println("Diashow neu gemischt.");
}

bool diashowNaechstesBild() {
  if (!sdVerfuegbar) return false;
  if (diashowIndex >= DIASHOW_ANZAHL) { diashowMischen(); return false; }
  char dateiname[16];
  sprintf(dateiname, "/%d.BMP", diashowReihenfolge[diashowIndex]);
  Serial.printf("Diashow: %s\n", dateiname);
  kinoNormal();
  if (!musikLaeuft) fill_solid(konzertLeds, KONZERT_LEDS, LOGO_NORMAL);
  FastLED.show();
  zeigeBMP(dateiname); diashowIndex++; return true;
}

void diashowSchritt() {
  if (!sdVerfuegbar) return;
  static unsigned long letzterWechsel=0;
  static bool erstStart=true;
  if (erstStart) { diashowMischen(); erstStart=false; letzterWechsel=millis(); return; }
  if (millis()-letzterWechsel < DIASHOW_PAUSE_NORMAL) return;
  letzterWechsel=millis(); diashowNaechstesBild();
}

void zeigeIntro() {
  if (sdVerfuegbar) {
    File f=SD.open(MGM_BILD);
    if (f) { f.close(); zeigeBMP(MGM_BILD); return; }
  }
  tft.fillScreen(DISP_BLACK);
  tft.drawCircle(80,64,55,0xFEA0); tft.drawCircle(80,64,52,0xFEA0);
  tft.setTextColor(0xFEA0); tft.setTextSize(2);
  tft.setCursor(44,30); tft.print("ARS");
  tft.setCursor(30,55); tft.print("GRATIA");
  tft.setCursor(52,80); tft.print("ARTIS");
  tft.setTextSize(1); tft.setTextColor(DISP_WHITE);
  tft.setCursor(22,108); tft.print("CodePlan GmbH");
}

void heimkinoAnimation() {
  Serial.println("Heimkino Animation gestartet!");
  FastLED.setBrightness(HELLIGKEIT);
  randomSeed(millis());
  displayAus();
  // for (int h=0; h<=HELLIGKEIT; h+=3) {
  //   for (int i=0; i<HEIMKINO_LEDS; i++) {
  //     if (i >= LAMPE_VON && i <= LAMPE_BIS)
  //       kinoLeds[i] = CRGB(min(255,h*3), min(180,h*2), min(30,h));
  //     else kinoLeds[i] = CRGB(h*2, h*2, h*2);
  //   }
  //   fill_solid(konzertLeds,KONZERT_LEDS,CRGB(60,0,0));
  //   FastLED.setBrightness(HELLIGKEIT); FastLED.show(); delay(20);
  // }
  kinoNotausgang();
  delay(500); vorhangZu(); delay(2000);
  kinoNotausgang(); vorhangAuf(); delay(500);
  dfSpiele(TRACK_LOEWE, VOL_LOEWE);
  zeigeIntro(); delay(6000);
  dfStop(); displayAus(); delay(500);
  dfSpiele(TRACK_2,VOL_TRACK_2);
  int kinoReihenfolge[DIASHOW_ANZAHL];
  for (int i=0; i<DIASHOW_ANZAHL; i++) kinoReihenfolge[i]=i+1;
  for (int i=DIASHOW_ANZAHL-1; i>0; i--) {
    int j=random(i+1), tmp=kinoReihenfolge[i];
    kinoReihenfolge[i]=kinoReihenfolge[j]; kinoReihenfolge[j]=tmp;
  }
  unsigned long kinoStart=millis(); int kinoIdx=0;
  while (millis()-kinoStart < KINO_DIASHOW_DAUER) {
    if (kinoIdx >= DIASHOW_ANZAHL) kinoIdx=0;
    char name[16]; sprintf(name, "/%d.BMP", kinoReihenfolge[kinoIdx++]);
    kinoNotausgang(); zeigeBMP(name);
    unsigned long bildStart=millis();
    while (millis()-bildStart < DIASHOW_PAUSE_KINO) {
      if (millis()-kinoStart >= KINO_DIASHOW_DAUER) break;
      delay(100);
    }
  }
  displayAus(); delay(500);
  kinoNotausgang(); zeigeBMP(ABSPANN_BILD); delay(2000); displayAus();
  // FastLED.setBrightness(HELLIGKEIT);
  // for (int h=0; h<=HELLIGKEIT; h+=3) {
  //   for (int i=0; i<HEIMKINO_LEDS; i++) {
  //     if (i >= LAMPE_VON && i <= LAMPE_BIS)
  //       kinoLeds[i] = CRGB(min(255,h*3), min(180,h*2), min(30,h));
  //     else kinoLeds[i] = CRGB(h*2, h*2, h*2);
  //   }
  //   fill_solid(konzertLeds,KONZERT_LEDS,CRGB(h,h,h));
  //   FastLED.setBrightness(HELLIGKEIT); FastLED.show(); delay(20);
  // }
  vorhangZu(); delay(2000); vorhangAuf();
  dfStop();
  Serial.println("Heimkino Animation beendet.");
}

// ── Loop ──────────────────────────────────────────────────────
void loop() {
  if (!musikLaeuft) fill_solid(konzertLeds, KONZERT_LEDS, LOGO_NORMAL);
  kinoNormal(); FastLED.show();

  // ── DEBUG: Pin-Zustände überwachen ───────────────────────────
  static unsigned long letztesPinLog = 0;
  if (millis() - letztesPinLog > 2000) {
    letztesPinLog = millis();
    Serial.printf("Pins — CodePlan:%d Heimkino:%d Musik:%d | triggerEmpfangen:%d musikLaeuft:%d\n",
      digitalRead(CODEPLAN_PIN), digitalRead(HEIMKINO_PIN),
      digitalRead(MUSIK_PIN), (int)triggerEmpfangen, (int)musikLaeuft);
  }

  if (triggerEmpfangen) {
    // Erste 15 Sekunden ignorieren — DFPlayer sendet beim Start Daten
    // die den BLE-Puffer stören können
    if (millis() < 15000) {
      triggerEmpfangen = false;
      Serial.println(">>> BLE Trigger ignoriert (Startup-Cooldown)");
    } else {
      Serial.println(">>> Auslöser: BLE TRIGGER");
      triggerEmpfangen=false; codePlanAnimation(); return;
    }
  }
  if (tasterGedrueckt(HEIMKINO_PIN)) {
    Serial.println(">>> Auslöser: HEIMKINO-Taster");
    heimkinoAnimation(); return;
  }
  if (tasterGedrueckt(CODEPLAN_PIN)) {
    Serial.println(">>> Auslöser: CODEPLAN-Taster");
    codePlanAnimation(); return;
  }

  if (tasterGedrueckt(MUSIK_PIN)) {
    if (musikLaeuft) {
      dfStop();
      fill_solid(konzertLeds, KONZERT_LEDS, LOGO_NORMAL); FastLED.show();
    } else {
      int track = random(MUSIK_TRACK_VON, MUSIK_TRACK_BIS + 1);
      dfSpiele(track, VOL_MUSIK); musikLaeuft = true;
      Serial.printf("Zufalls-Track: %d\n", track);
    }
  }

  if (musikLaeuft && dfVerfuegbar && dfPlayer.available()) {
    uint8_t type = dfPlayer.readType();
    if (type == DFPlayerPlayFinished) {
      musikLaeuft = false;
      fill_solid(konzertLeds, KONZERT_LEDS, LOGO_NORMAL); FastLED.show();
      Serial.println("Track beendet.");
    }
  }

  konzertSchritt();
  legoSchritt();
  diashowSchritt();
  delay(50);
}