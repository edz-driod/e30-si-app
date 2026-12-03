/*
  E30 SI plate – programma v2 (maketplatei)
  ESP32 + 74HC595 + 9 LED, vadība no telefona pa Bluetooth (BLE).

  Vajag: Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x
  (jaunā BLE bibliotēka <BLE.h>). LED slēgums tāds pats kā LED testam.

  Ko dara:
    - Servisa intervāli pēc km: eļļa, inspekcija, AUX (0 = izslēgts).
      LED: 5 zaļie = atlikums, dzeltenais = laiks servisam,
      sarkanie = pārsniegts par 1000 / 2000 / 3000 km.
    - Pārslēgšanas gaisma (apgriezieni): josla vai punkts, sākums / vidus /
      maksimums, mirgošana pie maksimuma, pārsniegšanas robeža.
    - Demo secības: lampu tests, mirgošana, ping-pong, piepildīt/iztukšot,
      apgriezienu demo.
    - Simulācija: apgriezieni un ātrums no telefona (nobraukums aug pats).
    - Īstās ieejas (vēlāk no paneļa caur tranzistoru, aktīvs LOW):
      GPIO33 = attāluma impulsi, GPIO32 = apgriezienu impulsi.

  Iestatījumi un nobraukums glabājas ESP32 atmiņā. Saglabā ar komandu W
  vai pats 2 s pēc pēdējās izmaiņas; nobraukumu – ik pēc 1 km.

  Komandas (BLE CMD vai Serial Monitor, katra savā rindā):
    q          nosūtīt visus iestatījumus
    p5200      simulētie apgriezieni        v90     simulētais ātrums km/h
    k100       pielikt 100 km (tikai SIM)   z0      atiestatīt servisu 0/1/2
    i0,10000   servisa 0 intervāls km       T0/T1   SI rādīt vienmēr / 10 s
    e1         pārslēgšanas gaisma ieslēgta c6      cilindri 4/5/6/8/10/12
    d0/d1      josla / punkts               u1      vidus ieslēgts
    r4000,5500,6300,6600   sākums, vidus, maksimums, pārsniegšanas robeža
    h8         mirgošana Hz                 w511    mirgojošo LED maska
    o0/o1/o2   pārsniegšana: izsl / Y-R3 / visi
    b1..b5     spilgtuma līmenis            B1,10   līmeņa 1 spilgtums %
    P1000      impulsi uz km                S0/S1   avots SIM / ieeja
    a0..a5     demo: stop / lampu tests / mirgot / ping-pong / piepildīt / apgr.
    W          saglabāt tūlīt

  STATE paziņojumi (pirmais baits = tips, līdz 20 baitiem, little-endian):
    'L' dzīvie dati, 'S' pārslēgšanas gaisma, 'V' servisi, 'M' pārējais.
*/

#include <Arduino.h>
#include <BLE.h>
#include <Preferences.h>

#if ESP_ARDUINO_VERSION_MAJOR < 4
#error "Šai programmai vajag esp32 kodolu 4.x (Boards Manager)"
#endif

#define FW_VER  2
#define CFG_VER 2

// Izejas (tās pašas, kas LED testam)
const int PIN_DATA  = 13;
const int PIN_CLOCK = 14;
const int PIN_LATCH = 16;
const int PIN_OE    = 17;   // aktīvs LOW
const int PIN_LED9  = 18;
// Ieejas (iekšējais pull-up, impulss = LOW)
const int PIN_DIST  = 33;
const int PIN_RPM   = 32;

static const BLEUUID SVC_UUID  ("e30a0001-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID CMD_UUID  ("e30a0002-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID STATE_UUID("e30a0003-0000-4b1d-9c2a-e30515b00001");

// LED biti: 0-4 zaļie, 5 dzeltenais, 6-8 sarkanie.
// 9 un 10 – spuldzes OIL SERVICE / INSPECTION (uz maketa nav, rāda lietotnē).
const uint16_t ALL_LEDS  = 0x1FF;
const uint16_t YR_LEDS   = 0x1E0;
const uint16_t LAMP_OIL  = 1 << 9;
const uint16_t LAMP_INSP = 1 << 10;

// ---------------------------------------------------------------- iestatījumi
struct __attribute__((packed)) Config {
  uint8_t  ver;
  uint16_t intervalKm[3];   // eļļa, inspekcija, AUX; 0 = izslēgts
  uint32_t resetAtM[3];     // nobraukums (m) atiestatīšanas brīdī
  uint32_t odoM;            // nobraukums kopš plates uzstādīšanas, m
  uint8_t  siShow;          // 0 vienmēr, 1 tikai 10 s pēc ieslēgšanas
  uint8_t  shiftOn;
  uint8_t  cyl;
  uint8_t  dispMode;        // 0 josla, 1 punkts
  uint16_t startRpm, midRpm, maxRpm, limitRpm;
  uint8_t  midOn;
  uint8_t  blinkHz;
  uint16_t blinkMask;
  uint8_t  overMode;        // 0 izslēgts, 1 Y-R3, 2 visi
  uint8_t  brightPct[5];
  uint8_t  brightLvl;       // 0..4
  uint16_t ppk;             // impulsi uz km
  uint8_t  src;             // 0 simulācija, 1 īstā ieeja
};

Config cfg;

void setDefaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.ver = CFG_VER;
  cfg.intervalKm[0] = 10000;
  cfg.intervalKm[1] = 20000;
  cfg.intervalKm[2] = 0;
  cfg.siShow = 0;
  cfg.shiftOn = 1;
  cfg.cyl = 6;
  cfg.dispMode = 0;
  cfg.startRpm = 4000;
  cfg.midRpm = 5500;
  cfg.maxRpm = 6300;
  cfg.limitRpm = 6600;
  cfg.midOn = 0;
  cfg.blinkHz = 8;
  cfg.blinkMask = ALL_LEDS;
  cfg.overMode = 2;
  const uint8_t pct[5] = { 10, 25, 50, 75, 100 };
  memcpy(cfg.brightPct, pct, 5);
  cfg.brightLvl = 2;
  cfg.ppk = 1000;           // pagaidu vērtība – kalibrēsim pēc mērījuma
  cfg.src = 0;
}

// ---------------------------------------------------------------- BLE paketes
struct __attribute__((packed)) LivePkt {
  char     t;               // 'L'
  uint8_t  anim;
  uint16_t leds;
  uint16_t rpm;
  uint8_t  speed;
  uint32_t odoM;
  uint8_t  flags;           // bit0 avots = ieeja, bit1 nesaglabāts
  uint8_t  simSpeed;
  uint16_t simRpm;
};
struct __attribute__((packed)) ShiftPkt {
  char     t;               // 'S'
  uint8_t  on, cyl, disp;
  uint16_t start, mid;
  uint8_t  midOn;
  uint16_t maxr, limit;
  uint8_t  hz;
  uint16_t mask;
  uint8_t  over;
};
struct __attribute__((packed)) SvcPkt {
  char     t;               // 'V'
  uint16_t km[3];
  uint32_t resetAt[3];
};
struct __attribute__((packed)) MiscPkt {
  char     t;               // 'M'
  uint8_t  pct[5];
  uint8_t  lvl;
  uint16_t ppk;
  uint8_t  src, siShow, fw;
};
static_assert(sizeof(LivePkt)  <= 20, "LivePkt par lielu");
static_assert(sizeof(ShiftPkt) <= 20, "ShiftPkt par lielu");
static_assert(sizeof(SvcPkt)   <= 20, "SvcPkt par lielu");
static_assert(sizeof(MiscPkt)  <= 20, "MiscPkt par lielu");

enum { P_LIVE = 1, P_SHIFT = 2, P_SVC = 4, P_MISC = 8, P_ALL = 15 };

// ---------------------------------------------------------------- stāvoklis
BLECharacteristic cmdChr;
BLECharacteristic stateChr;
QueueHandle_t cmdQueue;
Preferences prefs;

uint8_t  anim = 0;            // 0 nav, 1 lampu tests, 2 mirgot, 3 ping-pong, 4 piepildīt, 5 apgr. demo
uint32_t animStart = 0;
uint16_t simRpm = 0;
uint8_t  simSpeed = 0;
uint16_t inRpm = 0;
uint8_t  inSpeed = 0;
uint16_t curRpm = 0;
uint16_t curLeds = 0;
float    simMm = 0;
uint32_t distRem = 0;
uint32_t savedOdo = 0;
bool     dirty = false;
uint32_t dirtyAt = 0;
uint32_t siShowUntil = 0;
uint8_t  pending = P_ALL;

long clampL(long v, long lo, long hi) { return v < lo ? lo : (v > hi ? hi : v); }

// ---------------------------------------------------------------- ieejas (pārtraukumi)
portMUX_TYPE isrMux = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t distPulses = 0, distLastUs = 0;
volatile uint32_t rpmCount = 0, rpmFirstUs = 0, rpmLastUs = 0;

void IRAM_ATTR onDistPulse() {
  uint32_t now = micros();
  portENTER_CRITICAL_ISR(&isrMux);
  if (now - distLastUs > 200) { distPulses = distPulses + 1; distLastUs = now; }
  portEXIT_CRITICAL_ISR(&isrMux);
}

void IRAM_ATTR onRpmPulse() {
  uint32_t now = micros();
  portENTER_CRITICAL_ISR(&isrMux);
  if (rpmCount == 0 || now - rpmLastUs > 250) {
    if (rpmCount == 0) rpmFirstUs = now;
    rpmLastUs = now;
    rpmCount = rpmCount + 1;
  }
  portEXIT_CRITICAL_ISR(&isrMux);
}

void markDirty() { dirty = true; dirtyAt = millis(); pending |= P_LIVE; }

void addMeters(uint32_t m) {
  cfg.odoM += m;
  if (!dirty && cfg.odoM - savedOdo >= 1000) markDirty();   // saglabā ik pēc 1 km
}

void measureInputs() {
  static uint32_t lastRpm = 0, lastSpd = 0, lastSim = 0, spdPulses = 0;
  uint32_t now = millis();

  // Attālums no ieejas
  portENTER_CRITICAL(&isrMux);
  uint32_t p = distPulses;
  distPulses = 0;
  portEXIT_CRITICAL(&isrMux);
  if (cfg.src == 1) {
    spdPulses += p;
    if (p) {
      uint64_t num = (uint64_t)p * 1000 + distRem;
      addMeters((uint32_t)(num / cfg.ppk));
      distRem = (uint32_t)(num % cfg.ppk);
    }
  }
  if (now - lastSpd >= 500) {
    uint32_t dt = now - lastSpd;
    lastSpd = now;
    uint64_t kmh = (uint64_t)spdPulses * 3600000ULL / ((uint64_t)cfg.ppk * dt);
    inSpeed = (uint8_t)(kmh > 255 ? 255 : kmh);
    spdPulses = 0;
  }

  // Apgriezieni no ieejas: impulsi uz apgriezienu = cilindri / 2
  if (now - lastRpm >= 100) {
    lastRpm = now;
    uint32_t nowUs = micros();
    portENTER_CRITICAL(&isrMux);
    uint32_t n = rpmCount, first = rpmFirstUs, last = rpmLastUs;
    if (n >= 2) { rpmCount = 1; rpmFirstUs = last; }
    else if (nowUs - last > 600000) rpmCount = 0;
    portEXIT_CRITICAL(&isrMux);
    if (n >= 2 && last != first) {
      uint64_t r = (uint64_t)(n - 1) * 120000000ULL / ((uint64_t)(last - first) * cfg.cyl);
      inRpm = (uint16_t)(r > 20000 ? 20000 : r);
    } else if (nowUs - last > 600000) {
      inRpm = 0;
    }
  }

  // Simulētais brauciens
  uint32_t dts = now - lastSim;
  lastSim = now;
  if (cfg.src == 0 && simSpeed) {
    simMm += simSpeed * dts / 3.6f;          // km/h -> mm/ms
    if (simMm >= 1000.0f) {
      uint32_t m = (uint32_t)(simMm / 1000.0f);
      simMm -= m * 1000.0f;
      addMeters(m);
    }
  }
}

// ---------------------------------------------------------------- LED josla
void applyBrightness() {
  // ESP32 kodolā 4.x pilns diapazons ir 0..256; OE ir inversa (LOW = deg)
  uint32_t duty = (uint32_t)cfg.brightPct[cfg.brightLvl] * 256 / 100;
  ledcWrite(PIN_OE, 256 - duty);
}

void setBar(uint16_t mask) {
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, (uint8_t)(mask & 0xFF));
  digitalWrite(PIN_LATCH, HIGH);
  digitalWrite(PIN_LED9, (mask >> 8) & 1);
  curLeds = mask;
}

bool blinkOn(uint8_t hz) {
  uint32_t per = 1000 / (hz ? hz : 1);
  return (millis() % per) < per / 2;
}

int32_t remainM(int i) {
  return (int32_t)((int64_t)cfg.intervalKm[i] * 1000 - (int64_t)(cfg.odoM - cfg.resetAtM[i]));
}

uint16_t siMask() {
  int best = -1;
  float bestFrac = 1e9f;
  for (int i = 0; i < 3; i++) {
    if (!cfg.intervalKm[i]) continue;
    float f = remainM(i) / (cfg.intervalKm[i] * 1000.0f);
    if (f < bestFrac) { bestFrac = f; best = i; }
  }
  if (best < 0) return 0;
  int32_t rem = remainM(best);
  uint16_t m;
  if (rem > 0) {
    int n = (int)clampL((long)ceilf(bestFrac * 5), 1, 5);
    m = (1u << n) - 1;
  } else {
    m = 1u << 5;
    int32_t overKm = -rem / 1000;
    if (overKm >= 1000) m |= 1u << 6;
    if (overKm >= 2000) m |= 1u << 7;
    if (overKm >= 3000) m |= 1u << 8;
  }
  if (best == 0) m |= LAMP_OIL;
  else if (best == 1) m |= LAMP_INSP;
  return m;
}

uint16_t shiftMask(uint16_t rpm) {
  if (rpm < cfg.startRpm) return 0;
  if (cfg.overMode && rpm >= cfg.limitRpm) {
    bool on = blinkOn(cfg.blinkHz);
    if (cfg.overMode == 1) return on ? ALL_LEDS : (ALL_LEDS & ~YR_LEDS);
    return on ? ALL_LEDS : 0;
  }
  if (rpm >= cfg.maxRpm) return blinkOn(cfg.blinkHz) ? ALL_LEDS : (ALL_LEDS & ~cfg.blinkMask);
  long n;
  if (cfg.midOn && cfg.midRpm > cfg.startRpm && cfg.midRpm < cfg.maxRpm) {
    if (rpm < cfg.midRpm) n = 1 + (long)(rpm - cfg.startRpm) * 5 / (cfg.midRpm - cfg.startRpm);
    else                  n = 6 + (long)(rpm - cfg.midRpm) * 4 / (cfg.maxRpm - cfg.midRpm);
  } else {
    n = 1 + (long)(rpm - cfg.startRpm) * 9 / (cfg.maxRpm - cfg.startRpm);
  }
  n = clampL(n, 1, 9);
  return cfg.dispMode ? (uint16_t)(1u << (n - 1)) : (uint16_t)((1u << n) - 1);
}

uint16_t animMask(uint32_t t) {
  switch (anim) {
    case 1:   // lampu tests: pa vienam, tad visi
      if (t < 9 * 150) return 1u << (t / 150);
      if (t < 9 * 150 + 800) return ALL_LEDS | LAMP_OIL | LAMP_INSP;
      break;
    case 2:   // mirgot 3 s
      if (t < 3000) return blinkOn(cfg.blinkHz) ? ALL_LEDS : 0;
      break;
    case 3: { // ping-pong, līdz stop
      uint32_t s = (t / 80) % 16;
      return 1u << (s < 9 ? s : 16 - s);
    }
    case 4: { // piepildīt / iztukšot, līdz stop
      uint32_t s = (t / 120) % 18;
      uint32_t n = s <= 9 ? s : 18 - s;
      return (1u << n) - 1;
    }
  }
  anim = 0;
  pending |= P_LIVE;
  return 0;
}

void render() {
  uint32_t now = millis();
  uint32_t t = now - animStart;
  uint16_t rpm = cfg.src ? inRpm : simRpm;
  uint16_t mask = 0;

  if (anim == 5) {          // apgriezienu demo
    long top = (cfg.limitRpm > cfg.maxRpm ? cfg.limitRpm : cfg.maxRpm) + 300;
    long r;
    if (t < 3000)      r = 800 + (top - 800) * (long)t / 3000;
    else if (t < 4000) r = top;
    else if (t < 5500) r = top - (top - 800) * (long)(t - 4000) / 1500;
    else               r = -1;
    if (r < 0) { anim = 0; pending |= P_LIVE; }
    else { rpm = (uint16_t)r; mask = shiftMask(rpm); }
  } else if (anim) {
    mask = animMask(t);
  }

  if (anim == 0) {
    if (cfg.shiftOn && rpm >= cfg.startRpm) mask = shiftMask(rpm);
    else if (cfg.siShow == 0 || (int32_t)(siShowUntil - now) > 0) mask = siMask();
  }

  curRpm = rpm;
  setBar(mask);
}

// ---------------------------------------------------------------- saglabāšana
void saveNow() {
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  savedOdo = cfg.odoM;
  dirty = false;
  pending |= P_LIVE;
  Serial.println("Saglabāts");
}

void loadConfig() {
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) {
    prefs.getBytes("cfg", &cfg, sizeof(cfg));
    if (cfg.ver == CFG_VER && cfg.cyl && cfg.ppk && cfg.brightLvl < 5) {
      savedOdo = cfg.odoM;
      return;
    }
  }
  Serial.println("Iestatījumi nav atrasti – lieto noklusētos");
  prefs.clear();            // notīra arī v1 atslēgas
  setDefaults();
  saveNow();
}

void showSi() { siShowUntil = millis() + 10000; }

// ---------------------------------------------------------------- komandas
void handleCmd(const char *c) {
  char cmd = c[0];
  if (!cmd) return;
  long a[4] = { 0, 0, 0, 0 };
  int na = 0;
  const char *p = c + 1;
  while (*p && na < 4) {
    char *end;
    long v = strtol(p, &end, 10);
    if (end == p) break;
    a[na++] = v;
    p = end;
    if (*p == ',') p++; else break;
  }

  switch (cmd) {
    case 'q': pending |= P_ALL; break;
    case 'p': simRpm = (uint16_t)clampL(a[0], 0, 12000); break;
    case 'v': simSpeed = (uint8_t)clampL(a[0], 0, 250); break;
    case 'k':
      if (cfg.src == 0 && na) { addMeters((uint32_t)clampL(a[0], 0, 100000) * 1000); markDirty(); }
      break;
    case 'z':
      if (na && a[0] >= 0 && a[0] < 3) { cfg.resetAtM[a[0]] = cfg.odoM; showSi(); markDirty(); pending |= P_SVC; }
      break;
    case 'i':
      if (na == 2 && a[0] >= 0 && a[0] < 3) {
        cfg.intervalKm[a[0]] = (uint16_t)clampL(a[1], 0, 60000);
        showSi(); markDirty(); pending |= P_SVC;
      }
      break;
    case 'T': cfg.siShow = a[0] ? 1 : 0; showSi(); markDirty(); pending |= P_MISC; break;
    case 'e': cfg.shiftOn = a[0] ? 1 : 0; markDirty(); pending |= P_SHIFT; break;
    case 'c':
      if (a[0] == 4 || a[0] == 5 || a[0] == 6 || a[0] == 8 || a[0] == 10 || a[0] == 12) {
        cfg.cyl = (uint8_t)a[0]; markDirty();
      }
      pending |= P_SHIFT;
      break;
    case 'd': cfg.dispMode = a[0] ? 1 : 0; markDirty(); pending |= P_SHIFT; break;
    case 'u': cfg.midOn = a[0] ? 1 : 0; markDirty(); pending |= P_SHIFT; break;
    case 'r':
      if (na == 4) {
        long s = clampL(a[0], 1000, 9000);
        long x = clampL(a[2], s + 500, 9500);
        long m = clampL(a[1], s + 100, x - 100);
        long l = clampL(a[3], x, 9900);
        cfg.startRpm = s; cfg.midRpm = m; cfg.maxRpm = x; cfg.limitRpm = l;
        markDirty();
      }
      pending |= P_SHIFT;
      break;
    case 'h': cfg.blinkHz = (uint8_t)clampL(a[0], 1, 20); markDirty(); pending |= P_SHIFT; break;
    case 'w': cfg.blinkMask = (uint16_t)(a[0] & ALL_LEDS); markDirty(); pending |= P_SHIFT; break;
    case 'o': cfg.overMode = (uint8_t)clampL(a[0], 0, 2); markDirty(); pending |= P_SHIFT; break;
    case 'b':
      if (a[0] >= 1 && a[0] <= 5) { cfg.brightLvl = a[0] - 1; applyBrightness(); markDirty(); }
      pending |= P_MISC;
      break;
    case 'B':
      if (na == 2 && a[0] >= 1 && a[0] <= 5) {
        cfg.brightPct[a[0] - 1] = (uint8_t)clampL(a[1], 1, 100);
        applyBrightness(); markDirty();
      }
      pending |= P_MISC;
      break;
    case 'P': cfg.ppk = (uint16_t)clampL(a[0], 1, 60000); distRem = 0; markDirty(); pending |= P_MISC; break;
    case 'S': cfg.src = a[0] ? 1 : 0; simRpm = 0; simSpeed = 0; markDirty(); pending |= P_MISC; break;
    case 'a': anim = (uint8_t)clampL(a[0], 0, 5); animStart = millis(); pending |= P_LIVE; break;
    case 'W': saveNow(); break;
    default:
      Serial.printf("Nezināma komanda: %s\n", c);
      return;
  }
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
    char buf[24] = { 0 };
    size_t len = 0;
    const uint8_t *data = chr.getValue(&len);
    if (!data || !len) return;
    if (len > sizeof(buf) - 1) len = sizeof(buf) - 1;
    memcpy(buf, data, len);
    xQueueSend(cmdQueue, buf, 0);       // izpildām loop(), nevis BLE uzdevumā
  });

  stateChr = svc.createCharacteristic(STATE_UUID, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadOpen);
  stateChr.setDescription("Stavoklis");
  uint8_t zero[20] = { 0 };
  zero[0] = 'L';
  stateChr.setValue(zero, sizeof(zero));

  s = server.start();
  if (!s) { Serial.printf("Serveris neizdevās: %s\n", s.toString()); return; }

  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(SVC_UUID);
  s = adv.start();
  Serial.printf("Bluetooth: %s, nosaukums E30-SI\n", s ? "gatavs" : "kļūda");
}

void sendPkt(const void *pkt, size_t n) {
  if (stateChr.getSubscribedCount() > 0) stateChr.notify((const uint8_t *)pkt, n);
}

// Katrā ciklā ne vairāk kā viena pakete – lai BLE rinda nepārpildās
void publish() {
  if (pending & P_SHIFT) {
    pending &= ~P_SHIFT;
    ShiftPkt k = { 'S', cfg.shiftOn, cfg.cyl, cfg.dispMode, cfg.startRpm, cfg.midRpm, cfg.midOn,
                   cfg.maxRpm, cfg.limitRpm, cfg.blinkHz, cfg.blinkMask, cfg.overMode };
    sendPkt(&k, sizeof(k));
    return;
  }
  if (pending & P_SVC) {
    pending &= ~P_SVC;
    SvcPkt v;
    v.t = 'V';
    for (int i = 0; i < 3; i++) { v.km[i] = cfg.intervalKm[i]; v.resetAt[i] = cfg.resetAtM[i]; }
    sendPkt(&v, sizeof(v));
    return;
  }
  if (pending & P_MISC) {
    pending &= ~P_MISC;
    MiscPkt m;
    m.t = 'M';
    memcpy(m.pct, cfg.brightPct, 5);
    m.lvl = cfg.brightLvl;
    m.ppk = cfg.ppk;
    m.src = cfg.src;
    m.siShow = cfg.siShow;
    m.fw = FW_VER;
    sendPkt(&m, sizeof(m));
    return;
  }

  static uint32_t lastLive = 0;
  static LivePkt lastPkt = {};
  uint32_t now = millis();
  if (now - lastLive < 100) return;
  LivePkt L;
  L.t = 'L';
  L.anim = anim;
  L.leds = curLeds;
  L.rpm = curRpm;
  L.speed = cfg.src ? inSpeed : simSpeed;
  L.odoM = cfg.odoM;
  L.flags = (cfg.src ? 1 : 0) | (dirty ? 2 : 0);
  L.simSpeed = simSpeed;
  L.simRpm = simRpm;
  if (!(pending & P_LIVE) && memcmp(&L, &lastPkt, sizeof(L)) == 0) return;
  pending &= ~P_LIVE;
  lastLive = now;
  lastPkt = L;
  stateChr.setValue((const uint8_t *)&L, sizeof(L));
  sendPkt(&L, sizeof(L));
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

  pinMode(PIN_DIST, INPUT_PULLUP);
  pinMode(PIN_RPM, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_DIST), onDistPulse, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_RPM), onRpmPulse, FALLING);

  prefs.begin("e30si", false);
  loadConfig();
  applyBrightness();

  cmdQueue = xQueueCreate(16, 24);
  setupBle();

  anim = 1;                 // lampu tests pie palaišanas
  animStart = millis();
  siShowUntil = millis() + 12000;
  Serial.printf("E30 SI v%d. Nobraukums %lu m. Komandu saraksts – faila sākumā.\n", FW_VER, (unsigned long)cfg.odoM);
}

void loop() {
  char buf[24];
  while (xQueueReceive(cmdQueue, buf, 0) == pdTRUE) handleCmd(buf);
  readSerial();
  measureInputs();
  render();
  if (dirty && millis() - dirtyAt > 2000) saveNow();
  publish();
  delay(10);
}
