/*
  E30 SI plate – pirmā Bluetooth versija (maketplatei)
  ESP32 + 74HC595 + 9 LED, vadība no telefona/datora pa Bluetooth (BLE).

  Vajag: Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x
  (jaunā BLE bibliotēka <BLE.h>). Slēgums tāds pats kā LED testam.

  BLE serviss "E30-SI":
    CMD   (raksta telefons) – īsas teksta komandas, tās pašas der arī Serial Monitor:
      n0..n9   servisa josla: iedegt tik LED (arī vienkārši 0..9)
      p5200    apgriezieni no telefona (shift light režīms)
      x        atpakaļ uz servisa joslu
      t        pārbaude: LED pēc kārtas
      r        shift light demo
      b0..b255 spilgtums (arī + / -)
      s4000    shift light sākums, m6500 – maksimums
    STATE (lasa telefons, paziņojumi) – 11 baiti:
      [0] režīms, [1] LED skaits, [2-3] apgriezieni, [4] spilgtums,
      [5-6] sākums, [7-8] maksimums, [9-10] LED maska (little-endian)

  Iestatījumi glabājas ESP32 atmiņā un saglabājas arī bez strāvas.
*/

#include <Arduino.h>
#include <BLE.h>
#include <Preferences.h>

#if ESP_ARDUINO_VERSION_MAJOR < 4
#error "Šai programmai vajag esp32 kodolu 4.x (Boards Manager)"
#endif

const int PIN_DATA  = 13;
const int PIN_CLOCK = 14;
const int PIN_LATCH = 16;
const int PIN_OE    = 17;   // aktīvs LOW
const int PIN_LED9  = 18;

static const BLEUUID SVC_UUID  ("e30a0001-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID CMD_UUID  ("e30a0002-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID STATE_UUID("e30a0003-0000-4b1d-9c2a-e30515b00001");

enum Mode : uint8_t { MODE_SI = 0, MODE_RPM = 1, MODE_TEST = 2, MODE_DEMO = 3 };

struct __attribute__((packed)) StatePacket {
  uint8_t  mode;
  uint8_t  count;
  uint16_t rpm;
  uint8_t  bright;
  uint16_t start;
  uint16_t maxr;
  uint16_t leds;
};

StatePacket st = { MODE_SI, 5, 0, 128, 4000, 6500, 0 };
StatePacket lastSent = {};
uint32_t modeStart = 0;

BLECharacteristic cmdChr;
BLECharacteristic stateChr;
QueueHandle_t cmdQueue;
Preferences prefs;

// ---------------------------------------------------------------- LED josla
void applyBrightness() {
  // ESP32 kodolā 4.x pilns diapazons ir 0..256; OE ir inversa (LOW = deg)
  ledcWrite(PIN_OE, 256 - st.bright);
}

void setBar(uint16_t mask) {
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, (uint8_t)(mask & 0xFF));
  digitalWrite(PIN_LATCH, HIGH);
  digitalWrite(PIN_LED9, (mask >> 8) & 1);
  st.leds = mask;
}

uint16_t countMask(int n) {
  n = constrain(n, 0, 9);
  return (1u << n) - 1;
}

uint16_t rpmMask(int rpm) {
  if (rpm >= st.maxr) return ((millis() / 62) % 2) ? 0x1FF : 0;   // ~8 Hz mirgo
  if (rpm < st.start) return 0;
  int n = 1 + (long)(rpm - st.start) * 9 / (st.maxr - st.start);
  return countMask(n);
}

void render() {
  uint32_t t = millis() - modeStart;
  uint16_t mask = 0;
  switch (st.mode) {
    case MODE_SI:
      mask = countMask(st.count);
      break;
    case MODE_RPM:
      mask = rpmMask(st.rpm);
      break;
    case MODE_TEST:
      if (t < 9 * 200) mask = 1u << (t / 200);
      else if (t < 9 * 200 + 600) mask = 0x1FF;
      else { st.mode = MODE_SI; mask = countMask(st.count); }
      break;
    case MODE_DEMO:
      if (t < 2500)      st.rpm = 800 + (long)t * 6200 / 2500;
      else if (t < 3500) st.rpm = 7000;
      else if (t < 5000) st.rpm = 7000 - (long)(t - 3500) * 6200 / 1500;
      else { st.mode = MODE_SI; st.rpm = 0; }
      mask = (st.mode == MODE_DEMO) ? rpmMask(st.rpm) : countMask(st.count);
      break;
  }
  setBar(mask);
}

// ---------------------------------------------------------------- komandas
void saveSettings() {
  prefs.putUChar("count", st.count);
  prefs.putUChar("bright", st.bright);
  prefs.putUShort("start", st.start);
  prefs.putUShort("max", st.maxr);
}

void handleCmd(const char *c) {
  if (!c[0]) return;
  long v = atol(c + 1);
  switch (c[0]) {
    case 'n': st.count = constrain(v, 0, 9); st.mode = MODE_SI; saveSettings(); break;
    case 'p': st.rpm = constrain(v, 0, 12000); st.mode = MODE_RPM; break;
    case 'x': st.mode = MODE_SI; st.rpm = 0; break;
    case 't': st.mode = MODE_TEST; modeStart = millis(); break;
    case 'r': st.mode = MODE_DEMO; modeStart = millis(); break;
    case 'b': st.bright = constrain(v, 0, 255); applyBrightness(); saveSettings(); break;
    case '+': st.bright = min(255, st.bright + 32); applyBrightness(); saveSettings(); break;
    case '-': st.bright = max(0, st.bright - 32); applyBrightness(); saveSettings(); break;
    case 's': st.start = constrain(v, 1000, 9000);
              if (st.maxr < st.start + 500) st.maxr = st.start + 500;
              saveSettings(); break;
    case 'm': st.maxr = constrain(v, 1500, 9500);
              if (st.start > st.maxr - 500) st.start = st.maxr - 500;
              saveSettings(); break;
    default:
      if (c[0] >= '0' && c[0] <= '9') { st.count = c[0] - '0'; st.mode = MODE_SI; saveSettings(); }
      break;
  }
  Serial.printf("Komanda: %s\n", c);
}

void readSerial() {
  static char buf[24];
  static uint8_t len = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (len) { buf[len] = 0; handleCmd(buf); len = 0; }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = ch;
    }
  }
}

// ---------------------------------------------------------------- Bluetooth
void setupBle() {
  BTStatus s = BLE.begin("E30-SI");
  if (!s) { Serial.printf("BLE neizdevās: %s\n", s.toString()); return; }

  BLEServer server = BLE.createServer();
  server.onConnect([](BLEServer srv, const BLEConnInfo &conn) {
    Serial.printf("Telefons pieslēdzās (MTU %d)\n", conn.getMTU());
  });
  server.onDisconnect([](BLEServer srv, const BLEConnInfo &conn, uint8_t reason) {
    Serial.println("Telefons atvienojās");
    BLE.startAdvertising();
  });

  BLEService svc = server.createService(SVC_UUID);

  cmdChr = svc.createCharacteristic(CMD_UUID, BLEProperty::Write | BLEProperty::WriteNR, BLEPermission::WriteOpen);
  cmdChr.setDescription("Komandas");
  cmdChr.onWrite([](BLECharacteristic &chr, const BLEConnInfo &conn) {
    char buf[24] = {0};
    size_t len = 0;
    const uint8_t *data = chr.getValue(&len);
    if (!data || !len) return;
    if (len > sizeof(buf) - 1) len = sizeof(buf) - 1;
    memcpy(buf, data, len);
    xQueueSend(cmdQueue, buf, 0);       // izpildām loop(), nevis BLE uzdevumā
  });

  stateChr = svc.createCharacteristic(STATE_UUID, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadOpen);
  stateChr.setDescription("Stavoklis");
  stateChr.setValue((const uint8_t *)&st, sizeof(st));

  s = server.start();
  if (!s) { Serial.printf("Serveris neizdevās: %s\n", s.toString()); return; }

  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(SVC_UUID);
  s = adv.start();
  Serial.printf("Bluetooth: %s, nosaukums E30-SI\n", s ? "gatavs" : "kļūda");
}

void publishState() {
  static uint32_t last = 0;
  if (millis() - last < 100) return;
  last = millis();
  if (memcmp(&st, &lastSent, sizeof(st)) == 0) return;
  lastSent = st;
  stateChr.setValue((const uint8_t *)&st, sizeof(st));
  if (stateChr.getSubscribedCount() > 0) stateChr.notify();
}

// ---------------------------------------------------------------- setup/loop
void setup() {
  Serial.begin(115200);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LATCH, OUTPUT);
  pinMode(PIN_LED9, OUTPUT);
  setBar(0);
  ledcAttach(PIN_OE, 1000, 8);

  prefs.begin("e30si", false);
  st.count  = prefs.getUChar("count", 5);
  st.bright = prefs.getUChar("bright", 128);
  st.start  = prefs.getUShort("start", 4000);
  st.maxr   = prefs.getUShort("max", 6500);
  applyBrightness();

  cmdQueue = xQueueCreate(16, 24);
  setupBle();

  st.mode = MODE_TEST;            // īsa pārbaude pie palaišanas
  modeStart = millis();
  Serial.println("E30 SI BLE. Komandas: n0-n9, p5200, x, t, r, b128, s4000, m6500");
}

void loop() {
  char buf[24];
  while (xQueueReceive(cmdQueue, buf, 0) == pdTRUE) handleCmd(buf);
  readSerial();
  render();
  publishState();
  delay(10);
}
