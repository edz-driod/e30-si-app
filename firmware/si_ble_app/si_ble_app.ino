/*
  E30 SI plate – programma v3 (maketplatei)
  ESP32 + 74HC595 + 9 LED, vadība no telefona pa Bluetooth (BLE).

  Vajag: Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x
  (jaunā BLE bibliotēka <BLE.h>). LED slēgums tāds pats kā LED testam.

  Ko dara:
    Servisa grāmatiņa
      - 4 ieraksti: 0 eļļas maiņa, 1 inspekcija (abi rāda paneļa SI LED),
        2–3 atgādinājumi (veids no lietotnes saraksta, tikai telefonā).
      - Intervāls pēc km un/vai mēnešiem; "izdarīts" saglabā datumu un km
        un ieraksta vēsturē (pēdējie 12).
      - LED: 5 zaļie = atlikums, dzeltenais = laiks servisam,
        sarkanie = nokavēts par 1000/2000/3000 km vai 1/2/3 mēnešiem.
      - Pulksteni iestata telefons (komanda C); vēlāk to darīs RTC uz plates.
    Pārslēgšanas indikators
      - Profili: 0 Sports, 1 Eko, 2 izslēgts. Katram sākums un pārslēgšana,
        Sports arī limits. Līkne: vienmērīga / agrīna / vēlīna.
      - Signāls pie pārslēgšanas: mirgo visa / mirgo sarkanie / deg.
      - Limitētājs (Sports): izslēgts / zibšņi / pārmaiņus.
    Gaismas
      - Dienas un nakts spilgtums; nakts pēc gaismu ieejas (GPIO27 = LOW).
      - Efekti: LED pārbaude, Knight Rider, starta gaismas, elpošana,
        pārnesumu demo. Ieslēgšanas animācija pēc izvēles.
    Brauciens kopš ieslēgšanas: km, laiks kustībā, max apgriezieni, max ātrums.

  Ieejas (iekšējais pull-up, aktīvs LOW – vēlāk caur tranzistoru/optronu):
    GPIO33 attāluma impulsi, GPIO32 apgriezienu impulsi, GPIO27 gaismas.

  Iestatījumi un nobraukums glabājas ESP32 atmiņā: 2 s pēc pēdējās izmaiņas,
  nobraukums ik pēc 1 km, vēsture uzreiz.

  Komandas (BLE CMD vai Serial Monitor, katra savā rindā):
    q              nosūtīt visu              C1767000000   pulkstenis (unix s)
    p5200 / v90    simulēti apgr. / km/h     k100          +100 km (tikai simulācijā)
    z0[,laiks]     serviss 0 izdarīts        i0,10000,12   intervāls km, mēneši
    y2,3           atgādinājuma veids        D2,laiks      pēdējās reizes datums
    o245300        auto odometra rādījums    T0/T1         SI vienmēr / pirmās 10 s
    Y0/1/2         profils Sports/Eko/izsl.  r0,4000,6300,6600  profila sākums, pārslēgšana, limits
    l0,1           profila līkne 0/1/2       f0/f1         pildījums / punkts
    s0/1/2         signāls                   t0/1/2        temps lēni/vidēji/ātri
    x0/1/2         limitētājs                g6,6          dzinējs, cilindri
    b80,15         spilgtums diena,nakts %   L0/1/2        pēc gaismām / diena / nakts
    a0..a5         efekts (0 stop)           A0..3         ieslēgšanas animācija
    P1000          impulsi uz km             I0/I1         avots: simulācija / panelis
    j              jauns brauciens           W             saglabāt tūlīt

  STATE paziņojumi (pirmais baits = tips, līdz 20 baitiem, little-endian):
    'L' dzīvie dati, 'T' brauciens, 'G' indikators, 'M' pārējais,
    'V' viens serviss, 'H' viens vēstures ieraksts.
*/

#include <Arduino.h>
#include <BLE.h>
#include <Preferences.h>

#if ESP_ARDUINO_VERSION_MAJOR < 4
#error "Šai programmai vajag esp32 kodolu 4.x (Boards Manager)"
#endif

#define FW_VER  3
#define CFG_VER 3
#define HIST_N  12
#define MONTH_S 2629746UL     // vidējais mēnesis sekundēs

// Izejas (tās pašas, kas LED testam)
const int PIN_DATA   = 13;
const int PIN_CLOCK  = 14;
const int PIN_LATCH  = 16;
const int PIN_OE     = 17;    // aktīvs LOW
const int PIN_LED9   = 18;
// Ieejas
const int PIN_DIST   = 33;
const int PIN_RPM    = 32;
const int PIN_LIGHTS = 27;

static const BLEUUID SVC_UUID  ("e30a0001-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID CMD_UUID  ("e30a0002-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID STATE_UUID("e30a0003-0000-4b1d-9c2a-e30515b00001");

// LED biti: 0-4 zaļie, 5 dzeltenais, 6-8 sarkanie; 9/10 – uzraksti OIL SERVICE / INSPECTION
const uint16_t ALL_LEDS   = 0x1FF;
const uint16_t GREEN_LEDS = 0x01F;
const uint16_t RED_LEDS   = 0x1C0;
const uint16_t ODD_LEDS   = 0x155;
const uint16_t EVEN_LEDS  = 0x0AA;
const uint16_t LAMP_OIL   = 1 << 9;
const uint16_t LAMP_INSP  = 1 << 10;

// ---------------------------------------------------------------- iestatījumi
struct __attribute__((packed)) Svc {
  uint16_t km;              // 0 = pēc km neskaita
  uint8_t  months;          // 0 = pēc laika neskaita
  uint8_t  type;            // atgādinājumiem: veids no lietotnes saraksta, 0 = tukšs
  uint32_t doneOdoM;        // plates nobraukums, kad izdarīts
  uint32_t doneEpoch;       // datums, kad izdarīts (0 = nav zināms)
};
struct __attribute__((packed)) Prof {
  uint16_t start, shift, limit;
  uint8_t  curve;           // 0 vienmērīga, 1 agrīna, 2 vēlīna
};
struct __attribute__((packed)) Config {
  uint8_t  ver;
  Svc      svc[4];
  uint32_t odoM;            // nobraukums kopš plates uzstādīšanas, m
  int32_t  odoOffsetKm;     // auto odometrs = odoM/1000 + šis (0 = nav iestatīts)
  uint8_t  siShow;          // 0 vienmēr, 1 tikai pirmās 10 s
  uint8_t  profile;         // 0 Sports, 1 Eko, 2 izslēgts
  uint8_t  fill;            // 0 pildījums, 1 punkts
  uint8_t  style;           // 0 mirgo visa, 1 mirgo sarkanie, 2 deg
  uint8_t  tempo;           // 0 lēni, 1 vidēji, 2 ātri
  uint8_t  limiter;         // 0 izslēgts, 1 zibšņi, 2 pārmaiņus
  uint8_t  engine;          // lietotnes saraksta id
  uint8_t  cyl;
  Prof     prof[2];
  uint8_t  dayPct, nightPct;
  uint8_t  lightMode;       // 0 pēc gaismām, 1 diena, 2 nakts
  uint8_t  bootAnim;        // 0 nav, 1 LED pārbaude, 2 Knight Rider, 3 elpošana
  uint16_t ppk;             // impulsi uz km
  uint8_t  src;             // 0 simulācija, 1 panelis (ieejas)
};
struct __attribute__((packed)) HistEntry { uint8_t what; uint32_t epoch; uint32_t odoM; };
struct __attribute__((packed)) History { uint8_t head, count; HistEntry e[HIST_N]; };

Config  cfg;
History hist;

void setDefaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.ver = CFG_VER;
  cfg.svc[0] = { 10000, 12, 0, 0, 0 };   // eļļas maiņa
  cfg.svc[1] = { 20000, 24, 0, 0, 0 };   // inspekcija
  cfg.svc[2] = { 0, 12, 1, 0, 0 };       // tehniskā apskate
  cfg.svc[3] = { 0, 24, 3, 0, 0 };       // bremžu šķidrums
  cfg.siShow = 0;
  cfg.profile = 0;
  cfg.fill = 0;
  cfg.style = 0;
  cfg.tempo = 1;
  cfg.limiter = 1;
  cfg.engine = 6;           // M50
  cfg.cyl = 6;
  cfg.prof[0] = { 4000, 6300, 6600, 0 };
  cfg.prof[1] = { 1800, 2800, 0, 0 };
  cfg.dayPct = 80;
  cfg.nightPct = 15;
  cfg.lightMode = 0;
  cfg.bootAnim = 1;
  cfg.ppk = 1000;           // pagaidu vērtība – kalibrēsim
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
  uint8_t  flags;           // 0 ieeja, 1 nesaglabāts, 2 nakts, 3 pulkstenis, 4 gaismas ieslēgtas
  uint8_t  simSpeed;
  uint16_t simRpm;
  uint32_t pulses;          // attāluma impulsi kopš ieslēgšanas
};
struct __attribute__((packed)) TripPkt {
  char     t;               // 'T'
  uint32_t meters;
  uint32_t driveSec;
  uint16_t maxRpm;
  uint8_t  maxSpeed;
};
struct __attribute__((packed)) GearPkt {
  char     t;               // 'G'
  uint8_t  profile, fill, style, tempo, limiter, engine, cyl;
  uint16_t s0, h0, l0;
  uint8_t  c0;
  uint16_t s1, h1;
  uint8_t  c1;
};
struct __attribute__((packed)) MiscPkt {
  char     t;               // 'M'
  uint8_t  day, night, lightMode, bootAnim, siShow;
  uint16_t ppk;
  uint8_t  src, fw, histCount;
  int32_t  odoOffsetKm;
};
struct __attribute__((packed)) SvcPkt {
  char     t;               // 'V'
  uint8_t  idx;
  Svc      s;
};
struct __attribute__((packed)) HistPkt {
  char     t;               // 'H'
  uint8_t  idx;             // 0 = jaunākais
  HistEntry e;
};
static_assert(sizeof(LivePkt) <= 20, "LivePkt");
static_assert(sizeof(TripPkt) <= 20, "TripPkt");
static_assert(sizeof(GearPkt) <= 20, "GearPkt");
static_assert(sizeof(MiscPkt) <= 20, "MiscPkt");
static_assert(sizeof(SvcPkt)  <= 20, "SvcPkt");
static_assert(sizeof(HistPkt) <= 20, "HistPkt");

enum : uint16_t {
  P_LIVE = 1, P_TRIP = 2, P_GEAR = 4, P_MISC = 8,
  P_SVC0 = 16, P_SVC_ALL = 16 | 32 | 64 | 128, P_HIST = 256, P_ALL = 0x1FF
};

// ---------------------------------------------------------------- stāvoklis
BLECharacteristic cmdChr;
BLECharacteristic stateChr;
QueueHandle_t cmdQueue;
Preferences prefs;

uint8_t  anim = 0;            // 0 nav, 1 LED pārbaude, 2 Knight Rider, 3 starta gaismas, 4 elpošana, 5 pārnesumu demo
uint32_t animStart = 0, animLimit = 0, animRand = 0;
uint16_t simRpm = 0;
uint8_t  simSpeed = 0;
uint16_t inRpm = 0;
uint8_t  inSpeed = 0;
uint16_t curRpm = 0, srcRpm = 0;
uint8_t  srcSpeed = 0;
uint16_t curLeds = 0;
uint32_t curDuty = 9999;
bool     lightsOn = false;
float    simMm = 0;
uint32_t distRem = 0, rawPulses = 0;
uint32_t savedOdo = 0;
bool     dirty = false;
uint32_t dirtyAt = 0;
uint32_t siShowUntil = 0;
bool     clockValid = false;
uint32_t epochBase = 0;
uint32_t tripStartOdo = 0, tripDriveMs = 0;
uint16_t tripMaxRpm = 0;
uint8_t  tripMaxSpeed = 0;
uint16_t pending = P_ALL;
uint8_t  histSendIdx = 0;

long long clampLL(long long v, long long lo, long long hi) { return v < lo ? lo : (v > hi ? hi : v); }
uint32_t nowEpoch() { return clockValid ? epochBase + millis() / 1000 : 0; }
void markDirty() { dirty = true; dirtyAt = millis(); pending |= P_LIVE; }
void showSi() { siShowUntil = millis() + 10000; }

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

void addMeters(uint32_t m) {
  cfg.odoM += m;
  if (!dirty && cfg.odoM - savedOdo >= 1000) markDirty();   // saglabā ik pēc 1 km
}

void measureInputs() {
  static uint32_t lastRpm = 0, lastSpd = 0, lastSim = 0, spdPulses = 0;
  uint32_t now = millis();

  portENTER_CRITICAL(&isrMux);
  uint32_t p = distPulses;
  distPulses = 0;
  portEXIT_CRITICAL(&isrMux);
  rawPulses += p;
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

  // Apgriezieni: impulsi uz apgriezienu = cilindri / 2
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
    simMm += simSpeed * dts / 3.6f;           // km/h -> mm/ms
    if (simMm >= 1000.0f) {
      uint32_t m = (uint32_t)(simMm / 1000.0f);
      simMm -= m * 1000.0f;
      addMeters(m);
    }
  }

  lightsOn = digitalRead(PIN_LIGHTS) == LOW;
  srcRpm = cfg.src ? inRpm : simRpm;
  srcSpeed = cfg.src ? inSpeed : simSpeed;

  // Brauciens
  if (srcSpeed > 0 || srcRpm > 400) tripDriveMs += dts;
  if (srcRpm > tripMaxRpm) tripMaxRpm = srcRpm;
  if (srcSpeed > tripMaxSpeed) tripMaxSpeed = srcSpeed;
}

// ---------------------------------------------------------------- servisi
// Atlikušā daļa: 1 = tikko izdarīts, <= 0 = laiks. Atgriež false, ja neskaita.
bool svcState(int i, float &frac, int &overLvl) {
  const Svc &s = cfg.svc[i];
  bool any = false;
  frac = 1e9f;
  overLvl = 0;
  if (s.km) {
    any = true;
    int64_t rem = (int64_t)s.km * 1000 - (int64_t)(cfg.odoM - s.doneOdoM);
    float f = rem / (s.km * 1000.0f);
    if (f < frac) frac = f;
    if (rem < 0) { int l = (int)(-rem / 1000000); if (l > overLvl) overLvl = l; }
  }
  uint32_t now = nowEpoch();
  if (s.months && now && s.doneEpoch) {
    any = true;
    float per = s.months * (float)MONTH_S;
    float el = now > s.doneEpoch ? (float)(now - s.doneEpoch) : 0.0f;
    float f = 1.0f - el / per;
    if (f < frac) frac = f;
    if (el > per) { int l = (int)((el - per) / MONTH_S); if (l > overLvl) overLvl = l; }
  }
  if (overLvl > 3) overLvl = 3;
  return any;
}

uint16_t siMask() {
  int best = -1, bestLvl = 0;
  float bestFrac = 1e9f;
  for (int i = 0; i < 2; i++) {
    float f; int l;
    if (svcState(i, f, l) && f < bestFrac) { bestFrac = f; bestLvl = l; best = i; }
  }
  if (best < 0) return 0;
  uint16_t m;
  if (bestFrac > 0) {
    int n = (int)clampLL((long long)ceilf(bestFrac * 5), 1, 5);
    m = (1u << n) - 1;
  } else {
    m = 1u << 5;
    for (int k = 0; k < bestLvl; k++) m |= 1u << (6 + k);
  }
  return m | (best == 0 ? LAMP_OIL : LAMP_INSP);
}

// ---------------------------------------------------------------- pārslēgšanas indikators
uint8_t tempoHz() { static const uint8_t hz[3] = { 4, 8, 12 }; return hz[cfg.tempo < 3 ? cfg.tempo : 1]; }

bool blinkOn(uint8_t hz) {
  uint32_t per = 1000 / (hz ? hz : 1);
  return (millis() % per) < per / 2;
}

int activeProf() { return cfg.profile < 2 ? cfg.profile : -1; }

uint16_t shiftMask(uint16_t rpm, int pi) {
  const Prof &P = cfg.prof[pi];
  if (rpm < P.start) return 0;
  if (pi == 0 && cfg.limiter && rpm >= P.limit) {
    uint32_t ms = millis();
    if (cfg.limiter == 1) return (ms % 100) < 35 ? ALL_LEDS : 0;      // zibšņi
    return blinkOn(tempoHz()) ? ODD_LEDS : EVEN_LEDS;                 // pārmaiņus
  }
  if (rpm >= P.shift) {
    bool on = blinkOn(tempoHz());
    if (cfg.style == 0) return on ? ALL_LEDS : 0;
    if (cfg.style == 1) return on ? ALL_LEDS : (ALL_LEDS & ~RED_LEDS);
    return ALL_LEDS;
  }
  float f = (float)(rpm - P.start) / (float)(P.shift - P.start);
  if (P.curve == 1) f = powf(f, 0.6f);
  else if (P.curve == 2) f = powf(f, 1.7f);
  int n = (int)clampLL(1 + (long long)(f * 9), 1, 9);
  return cfg.fill ? (uint16_t)(1u << (n - 1)) : (uint16_t)((1u << n) - 1);
}

// ---------------------------------------------------------------- efekti
void startAnim(uint8_t a, uint32_t limitMs) {
  anim = a;
  animStart = millis();
  animLimit = limitMs;
  animRand = micros() % 1200;
  pending |= P_LIVE;
}
void endAnim() { anim = 0; animLimit = 0; pending |= P_LIVE; }

// Pārnesumu demo: Getrag 260 pārnesumu attiecības 3,83 / 2,20 / 1,40 / 1,00
long gearDemoRpm(uint32_t t, int pi) {
  const Prof &P = cfg.prof[pi];
  long top = P.shift + 150;
  long last = (pi == 0 && cfg.limiter) ? (long)P.limit + 150 : top;
  static const uint16_t dur[4] = { 1400, 1900, 2400, 2800 };
  static const float drop[4] = { 0, 0.57f, 0.64f, 0.71f };
  uint32_t t0 = 0;
  for (int g = 0; g < 4; g++) {
    long lo = g == 0 ? 1200 : (long)(top * drop[g]);
    long hi = g == 3 ? last : top;
    if (t < t0 + dur[g]) return lo + (hi - lo) * (long)(t - t0) / dur[g];
    t0 += dur[g];
  }
  if (t < t0 + 900) return last;
  t0 += 900;
  if (t < t0 + 1500) return last - (last - 900) * (long)(t - t0) / 1500;
  return -1;
}

uint16_t effectMask(uint32_t t) {
  switch (anim) {
    case 1:   // LED pārbaude
      if (t < 9 * 120) return 1u << (t / 120);
      if (t < 1080 + 350) return LAMP_OIL;
      if (t < 1080 + 700) return LAMP_INSP;
      if (t < 1080 + 1400) return ALL_LEDS | LAMP_OIL | LAMP_INSP;
      break;
    case 2: { // Knight Rider: galva + aste
      uint32_t s = (t / 70) % 16;
      uint32_t pos = s < 9 ? s : 16 - s;
      uint32_t tail = (s >= 1 && s <= 8) ? pos - 1 : pos + 1;
      return (1u << pos) | (1u << tail);
    }
    case 3: { // starta gaismas
      uint32_t out = 2400 + animRand;
      if (t < 800) return 1u << 6;
      if (t < 1600) return (1u << 6) | (1u << 7);
      if (t < out) return RED_LEDS;
      if (t < out + 300) return 0;
      uint32_t g = t - out - 300;
      if (g < 900) return ((g / 150) % 2 == 0) ? GREEN_LEDS : 0;
      break;
    }
    case 4:   // elpošana – spilgtumu maina render()
      return ALL_LEDS;
  }
  endAnim();
  return 0;
}

// ---------------------------------------------------------------- LED josla
void setBar(uint16_t mask) {
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, (uint8_t)(mask & 0xFF));
  digitalWrite(PIN_LATCH, HIGH);
  digitalWrite(PIN_LED9, (mask >> 8) & 1);
  curLeds = mask;
}

bool isNight() { return cfg.lightMode == 0 ? lightsOn : cfg.lightMode == 2; }

void setDuty(uint32_t duty) {
  if (duty == curDuty) return;
  curDuty = duty;
  ledcWrite(PIN_OE, 256 - duty);     // kodolā 4.x pilns diapazons 0..256, OE inversa
}

void render() {
  uint32_t now = millis();
  uint32_t t = now - animStart;
  uint16_t rpm = srcRpm;
  int pi = activeProf();
  uint16_t mask = 0;

  if (anim && animLimit && t >= animLimit) endAnim();
  if (anim == 5) {
    int dp = pi >= 0 ? pi : 0;
    long r = gearDemoRpm(t, dp);
    if (r < 0) endAnim();
    else { rpm = (uint16_t)r; mask = shiftMask(rpm, dp); }
  } else if (anim) {
    mask = effectMask(t);
  }
  if (!anim) {
    if (pi >= 0 && rpm >= cfg.prof[pi].start) mask = shiftMask(rpm, pi);
    else if (cfg.siShow == 0 || (int32_t)(siShowUntil - now) > 0) mask = siMask();
  }

  uint32_t duty = (uint32_t)(isNight() ? cfg.nightPct : cfg.dayPct) * 256 / 100;
  if (anim == 4) {
    float ph = (t % 2600) / 2600.0f;
    duty = (uint32_t)(duty * (0.5f - 0.5f * cosf(ph * 6.2832f)));
  }
  setDuty(duty);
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

void saveHist() { prefs.putBytes("hist", &hist, sizeof(hist)); }

void loadConfig() {
  memset(&hist, 0, sizeof(hist));
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) {
    prefs.getBytes("cfg", &cfg, sizeof(cfg));
    if (cfg.ver == CFG_VER && cfg.cyl && cfg.ppk) {
      savedOdo = cfg.odoM;
      if (prefs.getBytesLength("hist") == sizeof(hist)) prefs.getBytes("hist", &hist, sizeof(hist));
      if (hist.head >= HIST_N || hist.count > HIST_N) memset(&hist, 0, sizeof(hist));
      return;
    }
  }
  Serial.println("Iestatījumi nav atrasti – lieto noklusētos");
  prefs.clear();            // notīra arī vecās versijas datus
  setDefaults();
  saveNow();
}

void addHistory(uint8_t what, uint32_t epoch) {
  hist.e[hist.head] = { what, epoch, cfg.odoM };
  hist.head = (hist.head + 1) % HIST_N;
  if (hist.count < HIST_N) hist.count++;
  saveHist();
  histSendIdx = 0;
  pending |= P_HIST | P_MISC;
}

// ---------------------------------------------------------------- komandas
void handleCmd(const char *c) {
  char cmd = c[0];
  if (!cmd) return;
  long long a[4] = { 0, 0, 0, 0 };
  int na = 0;
  const char *p = c + 1;
  while (*p && na < 4) {
    char *end;
    long long v = strtoll(p, &end, 10);
    if (end == p) break;
    a[na++] = v;
    p = end;
    if (*p == ',') p++; else break;
  }
  bool slot = na >= 1 && a[0] >= 0 && a[0] < 4;
  bool prof = na >= 1 && (a[0] == 0 || a[0] == 1);

  switch (cmd) {
    case 'q': pending |= P_ALL; histSendIdx = 0; break;
    case 'C':
      if (a[0] > 1600000000LL) {
        epochBase = (uint32_t)a[0] - millis() / 1000;
        clockValid = true;
        for (int i = 0; i < 4; i++)                // pirmā reize – skaitām no šodienas
          if (cfg.svc[i].months && !cfg.svc[i].doneEpoch) { cfg.svc[i].doneEpoch = (uint32_t)a[0]; markDirty(); }
        pending |= P_LIVE | P_SVC_ALL;
      }
      break;
    case 'p': simRpm = (uint16_t)clampLL(a[0], 0, 12000); break;
    case 'v': simSpeed = (uint8_t)clampLL(a[0], 0, 250); break;
    case 'k':
      if (cfg.src == 0 && na) {
        uint32_t m = (uint32_t)clampLL(a[0], 0, 100000) * 1000;
        addMeters(m);
        tripStartOdo += m;                 // pielikti km nav brauciens
        markDirty();
      }
      break;
    case 'z':
      if (slot) {
        uint32_t e = (na >= 2 && a[1] > 0) ? (uint32_t)a[1] : nowEpoch();
        cfg.svc[a[0]].doneOdoM = cfg.odoM;
        cfg.svc[a[0]].doneEpoch = e;
        addHistory(a[0] < 2 ? 100 + a[0] : cfg.svc[a[0]].type, e);
        showSi(); markDirty(); pending |= P_SVC0 << a[0];
      }
      break;
    case 'i':
      if (slot && na >= 2) {
        cfg.svc[a[0]].km = (uint16_t)clampLL(a[1], 0, 60000);
        if (na >= 3) cfg.svc[a[0]].months = (uint8_t)clampLL(a[2], 0, 60);
        showSi(); markDirty(); pending |= P_SVC0 << a[0];
      }
      break;
    case 'y':
      if (na == 2 && (a[0] == 2 || a[0] == 3)) { cfg.svc[a[0]].type = (uint8_t)clampLL(a[1], 0, 250); markDirty(); pending |= P_SVC0 << a[0]; }
      break;
    case 'D':
      if (slot && na == 2) { cfg.svc[a[0]].doneEpoch = (uint32_t)clampLL(a[1], 0, 0xFFFFFFFFLL); showSi(); markDirty(); pending |= P_SVC0 << a[0]; }
      break;
    case 'o': cfg.odoOffsetKm = (int32_t)(a[0] - cfg.odoM / 1000); markDirty(); pending |= P_MISC; break;
    case 'T': cfg.siShow = a[0] ? 1 : 0; showSi(); markDirty(); pending |= P_MISC; break;
    case 'Y': cfg.profile = (uint8_t)clampLL(a[0], 0, 2); markDirty(); pending |= P_GEAR; break;
    case 'r':
      if (prof && na == 4) {
        Prof &P = cfg.prof[a[0]];
        long long s = clampLL(a[1], 500, 9000);
        long long h = clampLL(a[2], s + 300, 9500);
        P.start = (uint16_t)s;
        P.shift = (uint16_t)h;
        P.limit = (uint16_t)clampLL(a[3], h, 9900);
        markDirty();
      }
      pending |= P_GEAR;
      break;
    case 'l': if (prof && na == 2) { cfg.prof[a[0]].curve = (uint8_t)clampLL(a[1], 0, 2); markDirty(); } pending |= P_GEAR; break;
    case 'f': cfg.fill = a[0] ? 1 : 0; markDirty(); pending |= P_GEAR; break;
    case 's': cfg.style = (uint8_t)clampLL(a[0], 0, 2); markDirty(); pending |= P_GEAR; break;
    case 't': cfg.tempo = (uint8_t)clampLL(a[0], 0, 2); markDirty(); pending |= P_GEAR; break;
    case 'x': cfg.limiter = (uint8_t)clampLL(a[0], 0, 2); markDirty(); pending |= P_GEAR; break;
    case 'g':
      if (na == 2 && (a[1] == 4 || a[1] == 5 || a[1] == 6 || a[1] == 8 || a[1] == 10 || a[1] == 12)) {
        cfg.engine = (uint8_t)clampLL(a[0], 0, 250); cfg.cyl = (uint8_t)a[1]; markDirty();
      }
      pending |= P_GEAR;
      break;
    case 'b':
      if (na == 2) { cfg.dayPct = (uint8_t)clampLL(a[0], 1, 100); cfg.nightPct = (uint8_t)clampLL(a[1], 1, 100); markDirty(); }
      pending |= P_MISC;
      break;
    case 'L': cfg.lightMode = (uint8_t)clampLL(a[0], 0, 2); markDirty(); pending |= P_MISC; break;
    case 'A': cfg.bootAnim = (uint8_t)clampLL(a[0], 0, 3); markDirty(); pending |= P_MISC; break;
    case 'a': if (a[0] >= 1 && a[0] <= 5) startAnim((uint8_t)a[0], 0); else endAnim(); break;
    case 'P': cfg.ppk = (uint16_t)clampLL(a[0], 1, 60000); distRem = 0; markDirty(); pending |= P_MISC; break;
    case 'I': cfg.src = a[0] ? 1 : 0; simRpm = 0; simSpeed = 0; markDirty(); pending |= P_MISC; break;
    case 'j':
      tripStartOdo = cfg.odoM; tripDriveMs = 0; tripMaxRpm = 0; tripMaxSpeed = 0; pending |= P_TRIP;
      break;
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
  if (pending & P_GEAR) {
    pending &= ~P_GEAR;
    GearPkt g = { 'G', cfg.profile, cfg.fill, cfg.style, cfg.tempo, cfg.limiter, cfg.engine, cfg.cyl,
                  cfg.prof[0].start, cfg.prof[0].shift, cfg.prof[0].limit, cfg.prof[0].curve,
                  cfg.prof[1].start, cfg.prof[1].shift, cfg.prof[1].curve };
    sendPkt(&g, sizeof(g));
    return;
  }
  if (pending & P_MISC) {
    pending &= ~P_MISC;
    MiscPkt m = { 'M', cfg.dayPct, cfg.nightPct, cfg.lightMode, cfg.bootAnim, cfg.siShow,
                  cfg.ppk, cfg.src, FW_VER, hist.count, cfg.odoOffsetKm };
    sendPkt(&m, sizeof(m));
    return;
  }
  for (int i = 0; i < 4; i++) {
    if (pending & (P_SVC0 << i)) {
      pending &= ~(P_SVC0 << i);
      SvcPkt v;
      v.t = 'V';
      v.idx = (uint8_t)i;
      v.s = cfg.svc[i];
      sendPkt(&v, sizeof(v));
      return;
    }
  }
  if (pending & P_HIST) {
    if (histSendIdx >= hist.count) { pending &= ~P_HIST; histSendIdx = 0; }
    else {
      HistPkt h;
      h.t = 'H';
      h.idx = histSendIdx;
      h.e = hist.e[(hist.head + HIST_N - 1 - histSendIdx) % HIST_N];
      histSendIdx++;
      sendPkt(&h, sizeof(h));
      return;
    }
  }

  uint32_t now = millis();
  static uint32_t lastTrip = 0;
  static TripPkt lastT = {};
  if ((pending & P_TRIP) || now - lastTrip >= 1000) {
    TripPkt T = { 'T', cfg.odoM - tripStartOdo, tripDriveMs / 1000, tripMaxRpm, tripMaxSpeed };
    lastTrip = now;
    if ((pending & P_TRIP) || memcmp(&T, &lastT, sizeof(T)) != 0) {
      pending &= ~P_TRIP;
      lastT = T;
      sendPkt(&T, sizeof(T));
      return;
    }
  }

  static uint32_t lastLive = 0;
  static LivePkt lastPkt = {};
  if (now - lastLive < 100) return;
  LivePkt L;
  L.t = 'L';
  L.anim = anim;
  L.leds = curLeds;
  L.rpm = curRpm;
  L.speed = srcSpeed;
  L.odoM = cfg.odoM;
  L.flags = (cfg.src ? 1 : 0) | (dirty ? 2 : 0) | (isNight() ? 4 : 0) | (clockValid ? 8 : 0) | (lightsOn ? 16 : 0);
  L.simSpeed = simSpeed;
  L.simRpm = simRpm;
  L.pulses = rawPulses;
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
  pinMode(PIN_LIGHTS, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_DIST), onDistPulse, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_RPM), onRpmPulse, FALLING);

  prefs.begin("e30si", false);
  loadConfig();
  tripStartOdo = cfg.odoM;

  cmdQueue = xQueueCreate(16, 24);
  setupBle();

  static const uint8_t bootMap[4] = { 0, 1, 2, 4 };
  static const uint16_t bootLen[4] = { 0, 0, 2240, 2600 };
  uint8_t b = cfg.bootAnim < 4 ? cfg.bootAnim : 0;
  if (bootMap[b]) startAnim(bootMap[b], bootLen[b]);
  siShowUntil = millis() + 13000;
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
