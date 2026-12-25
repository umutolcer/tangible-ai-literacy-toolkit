// Reads four NFC readers and a slider, and sends one JSON line per change over USB (115200 baud).
// Key names are Turkish: okuyucu = reader, kart = card, surgu = slider,
// veri = data, fotograf = photo, denetim = human check.
// If the browser sends "?", the full state is sent again.
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

const uint8_t PIN_RST = 15;                       // shared by all four readers
const uint8_t SS_PIN[4] = {5, 4, 21, 6};          // data, photo, model, human check
const char* SLOT[4] = {"veri", "fotograf", "model", "denetim"};
const uint8_t PIN_SURGU = 7;
const bool SURGU_BAGLI = true;                    // set to false if no slider is connected
const int KACIRMA = 4;                            // missed reads before a card counts as removed

// tag UID to card code
struct Kart { const char* uid; const char* kod; };
const Kart KARTLAR[] = {
  {"04:A6:67:DA:6D:71:80", "V1"},  // data: day only
  {"04:EA:67:DA:6D:71:80", "V2"},  // data: day and night
  {"04:AA:67:DA:6D:71:80", "V3"},  // data: mostly dogs
  {"04:B2:67:DA:6D:71:80", "G1"},  // photo: cat, day
  {"04:A2:67:DA:6D:71:80", "G2"},  // photo: cat, night
  {"04:AE:67:DA:6D:71:80", "G3"},  // photo: dog, day
  {"04:B6:67:DA:6D:71:80", "G4"},  // photo: rabbit, day
  {"04:C2:67:DA:6D:71:80", "M1"},  // model: simple
  {"04:BE:67:DA:6D:71:80", "M2"},  // model: advanced
  {"04:BA:67:DA:6D:71:80", "D1"},  // fully automatic
  {"04:C6:67:DA:6D:71:80", "D2"},  // ask a human if unsure
  {"04:CA:67:DA:6D:71:80", "D3"},  // human checks everything
};

const char* kodBul(const String& uid) {
  for (const Kart& k : KARTLAR) if (uid == k.uid) return k.kod;
  return nullptr;
}

// writes to both USB ports
class IkiSeri : public Print {
 public:
  size_t write(uint8_t c) override { Serial.write(c); Serial0.write(c); return 1; }
  size_t write(const uint8_t* b, size_t n) override { Serial.write(b, n); Serial0.write(b, n); return n; }
} Seri;

MFRC522 okuyucu[4];
const char* durumYazi[4];
bool hazir[4];
String kart[4];                                   // UID of the card in each slot, empty if none
int kacirma[4];
int surguHam = -1;
float surguOrt = -1;
unsigned long sonSurgu = 0;

uint16_t sayac(MFRC522& o) {
  return (o.PCD_ReadRegister(MFRC522::TCounterValueRegH) << 8) | o.PCD_ReadRegister(MFRC522::TCounterValueRegL);
}

bool bilinenSurum(byte v) { return v == 0x88 || v == 0x90 || v == 0x91 || v == 0x92 || v == 0xB2 || v == 0x12; }

// is the reader there, and is its clock running?
void okuyucuKur(int i) {
  MFRC522& o = okuyucu[i];
  o.PCD_Init(SS_PIN[i], MFRC522::UNUSED_PIN);    // reset is handled in setup()
  byte v = o.PCD_ReadRegister(MFRC522::VersionReg);
  o.PCD_WriteRegister(MFRC522::ControlReg, 0x40); // start the timer
  delay(2);
  uint16_t a = sayac(o);
  delay(3);
  uint16_t b = sayac(o);
  hazir[i] = bilinenSurum(v) && a != b;
  durumYazi[i] = hazir[i] ? "hazir" : bilinenSurum(v) ? "uyku" : "yok";
  if (hazir[i]) o.PCD_SetAntennaGain(MFRC522::RxGain_max);
}

String uidYazi(const MFRC522::Uid& u) {
  String s;
  for (byte b = 0; b < u.size; b++) {
    if (b) s += ':';
    if (u.uidByte[b] < 0x10) s += '0';
    s += String(u.uidByte[b], HEX);
  }
  s.toUpperCase();
  return s;
}

void okuyucuYolla(int i) { Seri.printf("{\"t\":\"okuyucu\",\"slot\":\"%s\",\"durum\":\"%s\"}\n", SLOT[i], durumYazi[i]); }

void kartYolla(int i) {
  if (!kart[i].length()) { Seri.printf("{\"t\":\"kart\",\"slot\":\"%s\",\"uid\":null}\n", SLOT[i]); return; }
  const char* kod = kodBul(kart[i]);
  if (kod) Seri.printf("{\"t\":\"kart\",\"slot\":\"%s\",\"uid\":\"%s\",\"kod\":\"%s\"}\n", SLOT[i], kart[i].c_str(), kod);
  else Seri.printf("{\"t\":\"kart\",\"slot\":\"%s\",\"uid\":\"%s\",\"kod\":null}\n", SLOT[i], kart[i].c_str());
}

void surguYolla() {
  sonSurgu = millis();
  if (SURGU_BAGLI && surguHam >= 0) Seri.printf("{\"t\":\"surgu\",\"ham\":%d}\n", surguHam);
}

void hepsiniYolla() {
  for (int i = 0; i < 4; i++) okuyucuYolla(i);
  for (int i = 0; i < 4; i++) kartYolla(i);
  surguYolla();
}

void setup() {
  Serial.setTxTimeoutMs(0);                       // don't wait when no browser is connected
  Serial.begin(115200);
  Serial0.begin(115200);
  for (int i = 0; i < 4; i++) { pinMode(SS_PIN[i], OUTPUT); digitalWrite(SS_PIN[i], HIGH); }
  // readers sometimes start with the clock stopped, a hardware reset fixes it
  pinMode(PIN_RST, OUTPUT);
  digitalWrite(PIN_RST, LOW);
  delay(20);
  digitalWrite(PIN_RST, HIGH);
  delay(100);
  SPI.begin(18, 16, 17);                          // SCK, MISO, MOSI
  for (int i = 0; i < 4; i++) okuyucuKur(i);
  delay(300);
  Seri.println();
  hepsiniYolla();
}

void loop() {
  for (int i = 0; i < 4; i++) {
    if (!hazir[i]) continue;
    MFRC522& o = okuyucu[i];
    byte atqa[2];
    byte boy = sizeof(atqa);
    o.PCD_WriteRegister(MFRC522::TxModeReg, 0x00);
    o.PCD_WriteRegister(MFRC522::RxModeReg, 0x00);
    o.PCD_WriteRegister(MFRC522::ModWidthReg, 0x26);
    // WUPA also wakes a halted card, so a card is seen as long as it stays in the slot
    MFRC522::StatusCode d = o.PICC_WakeupA(atqa, &boy);
    String goren;
    if ((d == MFRC522::STATUS_OK || d == MFRC522::STATUS_COLLISION) && o.PICC_ReadCardSerial()) {
      goren = uidYazi(o.uid);
      o.PICC_HaltA();
    }
    if (goren.length()) {
      kacirma[i] = 0;
      if (goren != kart[i]) { kart[i] = goren; kartYolla(i); }
    } else if (kart[i].length() && ++kacirma[i] >= KACIRMA) {
      kart[i] = "";
      kacirma[i] = 0;
      kartYolla(i);
    }
  }
  if (SURGU_BAGLI) {
    long t = 0;
    for (int k = 0; k < 8; k++) t += analogRead(PIN_SURGU);
    surguOrt = surguOrt < 0 ? t / 8.0f : surguOrt * 0.8f + (t / 8.0f) * 0.2f;   // smooth out noise from the long cable
    int h = (int)surguOrt;
    if (surguHam < 0 || abs(h - surguHam) > 40) { surguHam = h; surguYolla(); }   // 1% on the slider is about 82 units
    else if (millis() - sonSurgu > 2000) surguYolla();
  }
  while (Serial.available() || Serial0.available()) {
    int c = Serial.available() ? Serial.read() : Serial0.read();
    if (c == '?') hepsiniYolla();
  }
  delay(5);
}
