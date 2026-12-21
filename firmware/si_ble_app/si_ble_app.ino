/*
  E30 SI plate – programma v7 (maketplatei un jaunajai SI platei)
  Vadība no telefona pa Bluetooth (BLE). Viens fails abām platēm – kājas izvēlas
  pēc Arduino IDE izvēlētās plates (ESP32 = maketplate, ESP32-S3 = SI plate v0.3).

  v7: jaunā SI plate (ESP32-S3-WROOM-1-N8)
    - Kāju tabula no plates v0.3. NELĀDĒT v6 vai vecāku šajā platē: tur kājas ir citas.
    - LED un abas spuldzes caur bīdreģistriem U2 -> U3 -> U10 (24 biti), spilgtums ar ~G PWM.
    - Ieslēdzot: ~G izslēgts -> +5VS -> nulles reģistros -> tikai tad LED. Citādi pēc
      ieslēgšanas LED uz mirkli iedegtos nejauši. Izejas O1–O8 (J5) v7 tur izslēgtas.
    - Gaismas (Kl. 58) lasa no TCA9555 pa I2C; ieslēgtas = augsts līmenis (maketplatē – zems).
    - Ieejām iekšējo pull-up nav: ārējie jau ir uz plates, un DIST līnijā (10k virknē)
      tas paceltu zemo līmeni virs atļautā.
    - Aizdedze (+15, ST1 13): izslēdzot pēc 1 s beidz braucienu, saglabā datus un izslēdz
      LED un +5VS; ieslēdzot – animācija un servisa rādījums. Bluetooth strādā arī
      ar izslēgtu aizdedzi. Ieslēdzot uz 2 min atveras jauna telefona pievienošana. Avotā "simulācija" aizdedzi neskatās (testiem ar USB vien).
    - Vēl NAV: miegs (patēriņš stāvot paliek liels – auto plati ilgi stāvot atvienot),
      CAN, J5 ieejas/izejas, RTC, bremžu lampa.
    Arduino IDE: plate "ESP32S3 Dev Module", USB CDC On Boot: Enabled,
      USB Mode: Hardware CDC and JTAG, Flash Size: 8MB, PSRAM: Disabled,
      Partition Scheme: "8M with spiffs (3MB APP/1.5MB SPIFFS)".

  v6: akumulatora spriegums un programmas atjaunināšana pa Bluetooth (OTA)
    - Spriegums no +30 (ST1 7) caur dalītāju 1M/220k: jaunajā platē GPIO1
      (moduļa kontakts 39), maketplatē GPIO35 (ja pieslēdz tādu pašu dalītāju).
      Plate mēra aiz aizsardzības diodes – lietotnē vienreiz kalibrē pēc
      multimetra (komanda N). Brīdinājumi: zem 12,0 V ar izslēgtu dzinēju,
      zem 13,0 V, kad dzinējs griežas ilgāk par 20 s, virs 15,0 V.
      Iedarbinot dzinēju, plate pieraksta zemāko spriegumu (akumulatora stāvoklim).
      Braucienu žurnālā – zemākais spriegums braucienā (ieskaitot iedarbināšanu).
    - OTA: lietotne sūta .bin failu pa atsevišķu Bluetooth īpašību (tikai ar
      PIN pievienots telefons, tikai stāvot ar izslēgtu dzinēju). Plate pārbauda
      SHA-256 un pati pārstartējas. Ja jaunā programma 20 s laikā nesāk strādāt
      un kodolā ir ieslēgta atgriešanās (rollback), palaižas iepriekšējā versija.
      .bin: Arduino IDE → Sketch → Export Compiled Binary.
      Partition Scheme: maketplatei "Minimal SPIFFS (1.9MB APP with OTA)",
      jaunajai platei (ESP32-S3, 8 MB) "8M with spiffs (3MB APP/1.5MB SPIFFS)".
      Pirmo reizi šo shēmu jāuzflešo ar USB vadu; nobraukums, PIN un
      iestatījumi paliek, braucienu žurnāls sāksies no jauna.

  v5: dzesēšanas šķidruma temperatūra un braucienu žurnāls
    - Temperatūra no paneļa devēja līnijas (ST1 14) caur dalītāju 100k/22k.
      Maketplatē GPIO34 (var pieslēgt potenciometru 3,3 V–GND), jaunajā platē GPIO2.
      Kalibrē lietotnē ar līdz 4 punktiem (spriegums → °C).
    - Brīdinājums (noklus. 105 °C): lēni mirgo 3 sarkanie LED. Trauksme
      (noklus. 112 °C): visa josla dubultzibšņos, svarīgāk par visu. Atslēdzas 3 °C zemāk.
    - Braucienu žurnāls: pēdējie 200 braucieni LittleFS failā /trips.bin
      (Arduino IDE: Partition Scheme ar SPIFFS, noklusētā der). Brauciens sākas,
      kad auto kustas vai dzinējs griežas; beidzas pēc 5 min stāvēšanas ar
      izslēgtu dzinēju (jaunajā platē – izslēdzot aizdedzi) vai ar komandu j.

  v4: drošība un izstrādes režīms
    - Bluetooth tikai ar PIN (6 cipari, katrai platei savs; glabājas atmiņā,
      redzams USB Serial Monitor pēc ieslēgšanas un uz plates uzlīmes).
      Telefons tiek atcerēts (bonding), PIN jāievada tikai pirmo reizi.
    - Jaunu telefonu var pievienot tikai 2 min pēc ieslēgšanas (v7 arī aizdedzes) vai pēc
      "Pievienot telefonu" no jau pievienota telefona. Kamēr neviena telefona
      nav, var pievienot jebkurā brīdī. Līdz 3 telefoniem.
    - Savienojumu bez PIN plate pārtrauc pēc 30 s.
    - Izstrādes komandas (p v k I F) darbojas tikai, ja DEV_BUILD 1
      (maketplate) vai no USB. Pārdošanas platēm DEV_BUILD 0.

  Vajag: Arduino IDE, esp32 kodols 4.x (jaunā BLE bibliotēka <BLE.h>).
  Maketplatei plate "ESP32 Dev Module", LED slēgums tāds pats kā LED testam (74HC595 + 9 LED).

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
      - Dienas un nakts spilgtums; nakts pēc gaismu ieejas.
      - Efekti: LED pārbaude, Knight Rider, starta gaismas, elpošana,
        pārnesumu demo. Ieslēgšanas animācija pēc izvēles.
    Brauciens kopš ieslēgšanas: km, laiks kustībā, max apgriezieni, max ātrums.

  Maketplates ieejas (iekšējais pull-up, aktīvs LOW):
    GPIO33 attāluma impulsi, GPIO32 apgriezienu impulsi, GPIO27 gaismas.
  SI plates ieejas: GPIO12 attālums (ST1 5), GPIO11 apgriezieni (ST1 4), TCA9555 P03 gaismas (J3 3),
    GPIO15 aizdedze (ST1 13, caur optronu: ieslēgta = LOW).

  Iestatījumi un nobraukums glabājas ESP32 atmiņā: 2 s pēc pēdējās izmaiņas,
  nobraukums ik pēc 1 km, vēsture uzreiz.

  Komandas (BLE CMD vai Serial Monitor, katra savā rindā). [dev] = tikai
  DEV_BUILD 1 vai USB:
    q              nosūtīt visu              C1767000000   pulkstenis (unix s)
    p5200 / v90    [dev] simulēti apgr./km/h k100          [dev] +100 km (simulācijā)
    z0[,laiks[,m]] serviss 0 izdarīts        i0,10000,12   intervāls km, mēneši
    y2,3           atgādinājuma veids        D2,laiks[,m]  pēdējās reizes datums
                   (m = metri kopš tā brīža, v7; bez m: z – tagad, D – km nemaina)
    o245300        auto odometra rādījums    T0/T1         SI vienmēr / pirmās 10 s
    Y0/1/2         profils Sports/Eko/izsl.  r0,4000,6300,6600  profila sākums, pārslēgšana, limits
    l0,1           profila līkne 0/1/2       f0/f1         pildījums / punkts
    s0/1/2         signāls                   t0/1/2        temps lēni/vidēji/ātri
    x0/1/2         limitētājs                g6,6          dzinējs, cilindri
    b80,15         spilgtums diena,nakts %   L0/1/2        pēc gaismām / diena / nakts
    a0..a5         efekts (0 stop)           A0..3         ieslēgšanas animācija
    P1000          impulsi uz km             I0/I1         [dev] avots: simulācija / panelis
    j              jauns brauciens           W             saglabāt tūlīt
    w5200          rādīt indikatoru 1,5 s (tikai stāvot; w0 beigt)
    c3410,92       kalibrēšanas punkts: devēja līnija mV, °C (aizstāj tuvu esošu)
    c1             dzēst 2. punktu (indekss)   c   dzēst visus punktus
    e105,112,1     brīdinājums °C, trauksme °C, rādīt uz LED 0/1
    u3400          [dev] simulētais devēja spriegums, mV
    N12450         akumulators: multimetrs tagad rāda 12,45 V (kalibrē); N – nodzēst
    n120,130,150   robežas ×0,1 V: zems (izslēgts), nelādē (strādā), par augstu
    B12600         [dev] simulētais akumulatora spriegums, mV (B0 – nav)
    h12            sūtīt braucienus, kuru numurs > 12
    Q              atvērt telefona pievienošanu uz 2 min
    U              aizmirst visus telefonus  F             [dev] rūpnīcas iestatījumi

  Tikai USB Serial Monitor:
    #pin           parādīt PIN               #pin123456    iestatīt PIN
    #pair          atvērt pievienošanu       #forget       aizmirst visus telefonus

  STATE paziņojumi (pirmais baits = tips, līdz 20 baitiem, little-endian):
    'L' dzīvie dati, 'T' brauciens, 'G' indikators, 'M' pārējais,
    'V' viens serviss, 'H' viens vēstures ieraksts,
    'X' drošība un plate (v4), 'E' noraidīta komanda (v4),
    'K' temperatūra (v5), 'Z' kalibrēšanas punkti (v5), 'R' viens brauciens (v5),
    'B' akumulators (v6), 'O' atjaunināšanas stāvoklis (v6).

  OTA īpašība (v6, rakstīšana ar atbildi, tikai ar PIN), pirmais baits = darbība:
    'B' + u32 izmērs + 32 B SHA-256   sākt     'D' + u32 nobīde + dati   daļa
    'E'                               beigt    'A'                       atcelt
*/

#include <Arduino.h>
#include <BLE.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <vector>
#include <algorithm>
#include <LittleFS.h>
#if CONFIG_IDF_TARGET_ESP32S3
#include <Wire.h>
#if !ARDUINO_USB_CDC_ON_BOOT
#error "SI platei vajag Tools -> USB CDC On Boot: Enabled (citādi USB nerāda PIN)"
#endif
#endif

#if ESP_ARDUINO_VERSION_MAJOR < 4
#error "Šai programmai vajag esp32 kodolu 4.x (Boards Manager)"
#endif

// Arduino IDE pati ieliek funkciju prototipus pirms pirmās funkcijas, t.i.
// pirms vēlāk definētajām struktūrām. Struktūras, kas ir funkciju parametros,
// tāpēc jāpiesaka jau šeit.
struct TripRec;
// Kodola āķis (C saite): atgriešanās pārbaudi atliekam līdz confirmFirmware()
extern "C" bool verifyRollbackLater();

#define FW_VER  7
#ifndef DEV_BUILD
#define DEV_BUILD 1           // maketplate: 1 (simulācija u.c. no telefona); pārdošanas platēm 0
#endif
#ifndef PAIR_WINDOW_MS
#define PAIR_WINDOW_MS  120000UL   // jauna telefona pievienošanas logs
#endif
#ifndef AUTH_TIMEOUT_MS
#define AUTH_TIMEOUT_MS 30000UL    // savienojums bez PIN tiek pārtraukts
#endif
#define MAX_BONDS 3
#ifndef VBAT_WARN_MS
#define VBAT_WARN_MS   10000UL      // zems / nelādē: cik ilgi jāturas, līdz brīdina
#endif
#ifndef VBAT_OVER_MS
#define VBAT_OVER_MS   5000UL       // par augstu
#endif
#ifndef VBAT_CHARGE_MS
#define VBAT_CHARGE_MS 20000UL      // pēc iedarbināšanas ģeneratoram dod laiku
#endif
#ifndef OTA_TIMEOUT_MS
#define OTA_TIMEOUT_MS 30000UL      // OTA atceļ, ja tik ilgi nav datu
#endif
#ifndef OTA_CONFIRM_MS
#define OTA_CONFIRM_MS 10000UL      // pēc OTA jaunā programma jānostrādā tik ilgi
#endif
#ifndef IGN_OFF_MS
#define IGN_OFF_MS 1000UL           // tik ilgi bez +15 = aizdedze izslēgta (īsu kritumu neskaita)
#endif
#ifndef IGN_ON_MS
#define IGN_ON_MS  50UL
#endif
#define MAX_CAL   4
#define TRIP_N    200               // braucieni platē (riņķī)
#ifndef TRIP_END_MS
#define TRIP_END_MS 300000UL        // 5 min stāvot ar izslēgtu dzinēju = brauciena beigas
#endif
#define CFG_VER 3
#define HIST_N  12
#define MONTH_S 2629746UL     // vidējais mēnesis sekundēs

#if CONFIG_IDF_TARGET_ESP32S3
// ---- jaunā SI plate v0.3 (kājas nolasītas no E30_SI_BT.kicad_pcb)
#define BOARD_NAME " (SI plate)"
// Bīdreģistri (caur U13 uz 5 V): ESP32 -> U2 (LED1–8) -> U3 (LED9, OIL, INSP) -> U10 (O1–O8)
const int PIN_SR_SER  = 38;
const int PIN_SR_SRCK = 39;
const int PIN_SR_RCK  = 40;
const int PIN_OE      = 41;   // G_LED: U2 un U3 ~G, aktīvs LOW, PWM = spilgtums
const int PIN_G_OUT   = 42;   // U10 ~G, aktīvs LOW; v7 izejas nelieto, tur HIGH
const int PIN_EN_5VS  = 45;   // +5VS (reģistri, LED, LM2903), aktīvs HIGH
const int PIN_BRKLAMP = 46;   // Q1 iedegina bremžu kluču lampu (ST1 18); v7 tur LOW
// Ieejas
const int PIN_DIST    = 12;   // ST1 5, 10k + zeners
const int PIN_RPM     = 11;   // LM2903 izeja, ārējais pull-up 10k
const int PIN_IGN     = 15;   // +15 (ST1 13) caur PC817: ieslēgta = LOW, ārējais pull-up 10k
const int PIN_TEMP    = 2;    // ST1 14 caur 100k/22k
const int PIN_VBAT    = 1;    // +30 caur 1M/220k
const int INPUT_KIND  = INPUT;
// I2C: TCA9555 (P03 = Kl. 58) un vēlāk PCF8563
const int PIN_SDA     = 47;
const int PIN_SCL     = 48;
const uint8_t TCA_ADDR  = 0x20;
const uint8_t TCA_KL58  = 1 << 3;
// Vēl nelietotās kājas (paliek neaktīvas): 3 BRK1, 4 BRK16, 5 MON5, 6–9 A1–A4, 10 NTC2 (ADC);
// 13 CYL, 14 SIRESET, 16 START, 17 INJ, 18 CEL, 21 SPEED, 35/36 CAN TX/RX, 37 EXP_INT.
// PC817 ieejas (arī START, INJ, CEL) invertē: 12 V ieejā = LOW.
#else
// ---- maketplate (ESP32 Dev Module)
#define BOARD_NAME " (maketplate)"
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
const int PIN_TEMP   = 34;    // ADC1, tikai ieeja
const int PIN_VBAT   = 35;    // ADC1, tikai ieeja (vajag tādu pašu dalītāju 1M/220k)
const int INPUT_KIND = INPUT_PULLUP;
#endif
const float TEMP_DIV = (100.0f + 22.0f) / 22.0f;   // dalītājs uz plates
const float VBAT_DIV = (1000.0f + 220.0f) / 220.0f;

static const BLEUUID SVC_UUID  ("e30a0001-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID CMD_UUID  ("e30a0002-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID STATE_UUID("e30a0003-0000-4b1d-9c2a-e30515b00001");
static const BLEUUID OTA_UUID  ("e30a0004-0000-4b1d-9c2a-e30515b00001");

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
  uint8_t  flags;           // 0 ieeja, 1 nesaglabāts, 2 nakts, 3 pulkstenis, 4 gaismas ieslēgtas, 5 aizdedze izslēgta (v7: LED nedeg)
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
  uint8_t  maxTemp;         // v5: °C + 40, 0 = nav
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
struct __attribute__((packed)) SecPkt {
  char     t;               // 'X'
  uint8_t  fw;
  uint8_t  devBuild;        // 1 = izstrādes komandas atļautas no telefona
  uint8_t  secure;          // 1 = Bluetooth tikai ar PIN
  uint8_t  pairSec;         // atlikušās pievienošanas loga sekundes, 255 = atvērts līdz pirmajam telefonam
  uint8_t  bonds, maxBonds;
  uint16_t rejected;        // noraidītās komandas kopš ieslēgšanas
  uint32_t uptime;          // s
  uint32_t logId;           // v5: braucienu žurnāla id (nejaušs; jauns pēc rūpnīcas iestatījumiem)
  uint16_t lastTrip;        // v5: pēdējā brauciena numurs
};
struct __attribute__((packed)) TempPkt {
  char     t;               // 'K'
  int16_t  c10;             // °C × 10, INT16_MIN = nezināma
  uint16_t mv;              // devēja līnijas spriegums, mV
  uint8_t  state;           // 0 normāli, 1 brīdinājums, 2 trauksme
  uint8_t  fault;           // 0 nav, 1 īsslēgums, 2 nav devēja / signāla
  uint8_t  n;               // kalibrēšanas punkti
  uint8_t  warn, alarm, led;
};
struct __attribute__((packed)) TCal { uint16_t mv; int16_t c; };
struct __attribute__((packed)) CalPkt {
  char     t;               // 'Z'
  uint8_t  n;
  TCal     pt[MAX_CAL];
};
struct __attribute__((packed)) TripRec {
  uint16_t seq;             // 1.., 0 = tukšs
  uint32_t epoch;           // sākums, 0 = nezināms
  uint8_t  m[3];            // attālums, m
  uint16_t driveSec;        // laiks kustībā
  uint8_t  idleMin;         // stāvot ar ieslēgtu dzinēju/aizdedzi, min
  uint8_t  maxSpeed;        // km/h
  uint8_t  maxRpm50;        // apgr./min ÷ 50
  uint8_t  maxTemp;         // °C + 40, 0 = nav
  uint8_t  minVbat;         // 0,1 V, 0 = nav
  uint16_t fuel10ml;        // 10 ml, 0 = nav
  uint8_t  flags;           // 1 brīdinājums, 2 trauksme, 4 brauciens turpinās
};
static_assert(sizeof(TripRec) == 19, "TripRec jābūt 19 B (faila /trips.bin formāts)");
struct __attribute__((packed)) TripRecPkt { char t; TripRec r; };   // 'R'
struct __attribute__((packed)) ErrPkt {
  char     t;               // 'E'
  char     cmd;
  uint8_t  code;            // 1 nezināma, 2 tikai izstrādei, 3 nepareizi dati, 4 telefonu limits
};
struct __attribute__((packed)) VbatPkt {
  char     t;               // 'B'
  uint16_t mv;              // akumulatora spriegums ar kalibrāciju, mV (0 = nav mērījuma)
  uint16_t crankMv;         // zemākais, pēdējo reizi iedarbinot, mV (0 = vēl nav)
  int16_t  calMv;           // kalibrācijas nobīde, mV
  uint8_t  state;           // 0 normāli, 1 zems (dzinējs izslēgts), 2 nelādē, 3 par augstu
  uint8_t  fault;           // 0 nav, 1 nav mērījuma
  uint8_t  low, charge, over;   // robežas ×0,1 V
  uint8_t  engine;          // 1 = dzinējs griežas
};
struct __attribute__((packed)) OtaPkt {
  char     t;               // 'O'
  uint8_t  state;           // 0 nav, 1 notiek, 2 gatavs (plate pārstartējas), 3 kļūda
  uint8_t  err;             // 1 dzinējs/kustība, 2 nevar sākt, 3 secība, 4 rakstīšana, 5 garums, 6 pārbaude, 7 noildze, 8 nav sākts
  uint32_t off;             // saņemtie baiti
  uint16_t mtu;             // savienojuma MTU (datu daļa ≤ MTU − 8)
};
static_assert(sizeof(LivePkt) <= 20, "LivePkt");
static_assert(sizeof(SecPkt) <= 20, "SecPkt");
static_assert(sizeof(TempPkt) <= 20, "TempPkt");
static_assert(sizeof(CalPkt) <= 20, "CalPkt");
static_assert(sizeof(VbatPkt) <= 20, "VbatPkt");
static_assert(sizeof(OtaPkt) <= 20, "OtaPkt");
static_assert(sizeof(TripRec) == 19, "TripRec");
static_assert(sizeof(TripRecPkt) == 20, "TripRecPkt");
static_assert(sizeof(TripPkt) <= 20, "TripPkt");
static_assert(sizeof(GearPkt) <= 20, "GearPkt");
static_assert(sizeof(MiscPkt) <= 20, "MiscPkt");
static_assert(sizeof(SvcPkt)  <= 20, "SvcPkt");
static_assert(sizeof(HistPkt) <= 20, "HistPkt");

enum : uint16_t {
  P_LIVE = 1, P_TRIP = 2, P_GEAR = 4, P_MISC = 8,
  P_SVC0 = 16, P_SVC_ALL = 16 | 32 | 64 | 128, P_HIST = 256, P_SEC = 512, P_ERR = 1024,
  P_TEMP = 2048, P_CAL = 4096, P_TRIPS = 8192, P_VBAT = 16384, P_OTA = 32768,
  P_ALL = 0x3FF | P_TEMP | P_CAL | P_VBAT   // viss, izņemot kļūdu, braucienu sūtīšanu un OTA
};

// ---------------------------------------------------------------- stāvoklis
BLECharacteristic cmdChr;
BLECharacteristic stateChr;
BLECharacteristic otaChr;
BLEServer bleServer;
BLESecurity bleSec;
QueueHandle_t cmdQueue;
QueueHandle_t authQueue;
Preferences prefs;
Preferences secPrefs;         // PIN atsevišķi – rūpnīcas iestatījumi to nedzēš

// drošība
struct AuthEvt { uint16_t handle; uint8_t ok; };
uint32_t pinCode = 0;
uint32_t pairUntil = 0;
bool     pairWasOpen = false;
std::vector<BTAddress> knownBonds;
uint32_t dropAllAt = 0;
bool     bleOk = false;
uint16_t rejectedCmds = 0;
char     errCmd = 0;
uint8_t  errCode = 0;
// priekšskatījums no lietotnes
uint16_t previewRpm = 0;
uint32_t previewUntil = 0;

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
bool     powerOn = true;      // LED un ieejas strādā; SI platē = aizdedze ieslēgta (vai simulācija)
uint8_t  histSendIdx = 0;

long long clampLL(long long v, long long lo, long long hi) { return v < lo ? lo : (v > hi ? hi : v); }
uint32_t nowEpoch() { return clockValid ? epochBase + millis() / 1000 : 0; }
void markDirty() { dirty = true; dirtyAt = millis(); pending |= P_LIVE; }
void showSi() { siShowUntil = millis() + 10000; }

// ---------------------------------------------------------------- temperatūra
struct __attribute__((packed)) TempCfg {
  uint8_t ver;              // 1
  uint8_t n;                // kalibrēšanas punkti (kārtoti pēc mV)
  TCal    pt[MAX_CAL];
  uint8_t warn, alarm;      // °C
  uint8_t led;              // 1 = brīdinājumi uz LED joslas
};
TempCfg  tcfg;
float    tempMv = -1;         // filtrēts devēja līnijas spriegums, mV (-1 = vēl nav)
uint16_t simTempMv = 0;       // [dev] simulācijā
int16_t  tempC10 = INT16_MIN; // °C × 10
uint8_t  tState = 0, tFault = 2;

void tempDefaults() {
  memset(&tcfg, 0, sizeof(tcfg));
  tcfg.ver = 1; tcfg.warn = 105; tcfg.alarm = 112; tcfg.led = 1;
}
void saveTemp() { prefs.putBytes("tcfg", &tcfg, sizeof(tcfg)); }
void loadTemp() {
  if (prefs.getBytesLength("tcfg") == sizeof(tcfg)) prefs.getBytes("tcfg", &tcfg, sizeof(tcfg));
  if (tcfg.ver != 1 || tcfg.n > MAX_CAL || tcfg.alarm <= tcfg.warn) tempDefaults();
}
void sortCal() {
  std::sort(tcfg.pt, tcfg.pt + tcfg.n, [](const TCal &a, const TCal &b) { return a.mv < b.mv; });
}
// spriegums → °C ×10 pa kalibrēšanas punktiem (lineāri starp tiem, ārpus – pēc tuvākā posma)
int16_t mvToC10(float mv) {
  if (tcfg.n < 2) return INT16_MIN;
  int i = 0;
  while (i < tcfg.n - 2 && mv > tcfg.pt[i + 1].mv) i++;
  const TCal &a = tcfg.pt[i], &b = tcfg.pt[i + 1];
  if (b.mv == a.mv) return INT16_MIN;
  float c = a.c + (b.c - a.c) * (mv - a.mv) / (float)(b.mv - a.mv);
  if (c < -40) c = -40;
  if (c > 150) c = 150;
  return (int16_t)lroundf(c * 10);
}
void measureTemp() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;
  float mv;
  if (cfg.src == 1) mv = analogReadMilliVolts(PIN_TEMP) * TEMP_DIV;
  else mv = simTempMv;
  tempMv = tempMv < 0 ? mv : tempMv + (mv - tempMv) * 0.2f;
  uint8_t f = 0;
  if (!powerOn) { f = 2; tempMv = -1; }                   // bez aizdedzes devēja līnijai nav barošanas
  else if (cfg.src == 0 && simTempMv == 0) f = 2;              // simulācijā nav iestatīts
  else if (tempMv < 150) f = 1;                           // līnija pie masas
  else if (tempMv > 11000) f = 2;                         // devējs atvienots
  int16_t c10 = f ? INT16_MIN : mvToC10(tempMv);
  uint8_t st = 0;
  if (c10 != INT16_MIN) {
    int c = c10 / 10;
    if (c >= tcfg.alarm || (tState == 2 && c > tcfg.alarm - 3)) st = 2;
    else if (c >= tcfg.warn || (tState >= 1 && c > tcfg.warn - 3)) st = 1;
  }
  if (st != tState || f != tFault) pending |= P_TEMP;
  tFault = f; tState = st; tempC10 = c10;
}
uint8_t tempByte() { return tempC10 == INT16_MIN ? 0 : (uint8_t)constrain(tempC10 / 10 + 40, 1, 255); }

// ---------------------------------------------------------------- akumulators
struct __attribute__((packed)) VbatCfg {
  uint8_t ver;              // 1
  int16_t calMv;            // nobīde pret multimetru (diode, vadi, ADC), mV
  uint8_t low, charge, over;    // ×0,1 V
};
VbatCfg  vcfg;
float    vbatRaw = -1;        // filtrēts mērījums bez kalibrācijas, mV (-1 = vēl nav)
float    vbatMv = -1;         // ar kalibrāciju, mV (-1 = nav mērījuma)
uint16_t simVbatMv = 0;       // [dev] simulācijā
uint16_t crankMv = 0;         // zemākais spriegums pēdējā iedarbināšanā
uint32_t crankEndMs = 0;      // kad beidzās iedarbināšana
bool     crankNew = false;    // braucienu žurnālam vēl nav pieskaitīts
uint8_t  vState = 0, vFault = 1;
bool     engineOn = false;
uint32_t engineOnSince = 0;
uint8_t  tripMinVbat = 0;     // ×0,1 V, 0 = nav

void vbatDefaults() { vcfg = { 1, 0, 120, 130, 150 }; }
void saveVbat() { prefs.putBytes("vcfg", &vcfg, sizeof(vcfg)); }
void loadVbat() {
  if (prefs.getBytesLength("vcfg") == sizeof(vcfg)) prefs.getBytes("vcfg", &vcfg, sizeof(vcfg));
  if (vcfg.ver != 1 || !(vcfg.low < vcfg.charge && vcfg.charge < vcfg.over)) vbatDefaults();
}
uint8_t vbatByte() { return vbatMv < 0 ? 0 : (uint8_t)constrain(lroundf(vbatMv / 100.0f), 1, 255); }

void measureVbat() {
  static uint32_t last = 0, wantSince = 0, turnSince = 0, stopSince = 0;
  static uint8_t want = 0;
  static bool cranking = false;
  static float crankMin = 0;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;
  float raw = cfg.src == 1 ? analogReadMilliVolts(PIN_VBAT) * VBAT_DIV : (float)simVbatMv;
  // filtrs; no "nav sprieguma" uz īstu vērtību pārejam uzreiz, nevis lēnām
  vbatRaw = (vbatRaw < 3000 || raw < 3000) ? raw : vbatRaw + (raw - vbatRaw) * 0.3f;
  uint8_t f = (cfg.src == 0 && simVbatMv == 0) || vbatRaw < 3000 ? 1 : 0;   // nav sprieguma / dalītāja
  vbatMv = f ? -1 : vbatRaw + vcfg.calMv;

  // dzinējs: griežas, ja > 400 apgr./min; iedarbināšana = no pirmajiem impulsiem līdz 2 s stabilai darbībai
  bool on = srcRpm > 400;
  if (on != engineOn) { engineOn = on; engineOnSince = now; pending |= P_VBAT; }
  if (!cranking && !engineOn && srcRpm > 0) { cranking = true; crankMin = 1e9f; turnSince = now; stopSince = 0; }
  if (cranking) {
    if (vbatMv > 0 && vbatMv < crankMin) crankMin = vbatMv;
    bool done = engineOn && now - engineOnSince >= 2000;
    if (srcRpm == 0) { if (!stopSince) stopSince = now; } else stopSince = 0;
    bool failed = stopSince && now - stopSince >= 3000;
    if (done || failed || now - turnSince > 30000) {
      cranking = false;
      if (crankMin < 1e8f) { crankMv = (uint16_t)crankMin; crankEndMs = now; crankNew = true; pending |= P_VBAT; }
    }
  }

  // brīdinājumi ar aizturi un 0,2 V histerēzi
  uint8_t w = 0;
  if (!f) {
    float mv = vbatMv, lo = vcfg.low * 100.0f, ch = vcfg.charge * 100.0f, ov = vcfg.over * 100.0f;
    if (mv > ov || (vState == 3 && mv > ov - 200)) w = 3;
    else if (engineOn && now - engineOnSince >= VBAT_CHARGE_MS && (mv < ch || (vState == 2 && mv < ch + 200))) w = 2;
    else if (!engineOn && !cranking && (mv < lo || (vState == 1 && mv < lo + 200))) w = 1;
  }
  if (w != want) { want = w; wantSince = now; }
  uint32_t delayMs = want == 3 ? VBAT_OVER_MS : VBAT_WARN_MS;
  uint8_t st = vState;
  if (want == 0) st = 0;
  else if (want != vState && now - wantSince >= delayMs) st = want;
  if (st != vState || f != vFault) pending |= P_VBAT;
  vState = st; vFault = f;
}

// ---------------------------------------------------------------- OTA (atjaunināšana pa Bluetooth)
volatile uint8_t  otaState = 0;   // 0 nav, 1 notiek, 2 gatavs (pārstartē), 3 kļūda
volatile uint8_t  otaErr = 0;
volatile uint32_t otaSize = 0, otaOff = 0, otaLastMs = 0;
volatile bool     otaNotify = false;
uint32_t otaRestartAt = 0;
uint8_t  otaBuf[520];

void otaFail(uint8_t e) {
  if (otaState == 1) Update.abort();
  otaState = 3; otaErr = e; otaNotify = true;
}
// Izsauc BLE uzdevums. Telefons saņem atbildi, kad funkcija beidzas – tā ir plūsmas kontrole.
void otaWrite(const uint8_t *d, size_t n) {
  if (!n) return;
  otaLastMs = millis();
  switch (d[0]) {
    case 'B': {
      if (n != 37) { otaFail(2); return; }
      if (srcRpm || srcSpeed) { otaFail(1); return; }      // tikai stāvot ar izslēgtu dzinēju
      if (otaState == 1) Update.abort();
      uint32_t size;
      memcpy(&size, d + 1, 4);
      char hex[65];
      for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", d[5 + i]);
      if (!size || !Update.begin(size)) { Serial.printf("OTA: nevar sākt (%s)\n", Update.errorString()); otaState = 0; otaFail(2); return; }
      otaState = 1;
      if (!Update.setSHA256(hex)) { otaFail(2); return; }
      otaSize = size; otaOff = 0; otaErr = 0; otaNotify = true;
      Serial.printf("OTA: sāk, %lu B\n", (unsigned long)size);
      break;
    }
    case 'D': {
      if (otaState != 1) { if (otaState != 3) otaFail(8); return; }
      if (n < 6) { otaFail(3); return; }
      uint32_t off;
      memcpy(&off, d + 1, 4);
      size_t len = n - 5;
      if (off != otaOff) { otaFail(3); return; }
      if (otaOff + len > otaSize || len > sizeof(otaBuf)) { otaFail(5); return; }
      memcpy(otaBuf, d + 5, len);
      if (Update.write(otaBuf, len) != len) { Serial.printf("OTA: rakstīšana (%s)\n", Update.errorString()); otaFail(4); return; }
      otaOff = otaOff + len;
      if ((otaOff & 0xFFFF) < len) otaNotify = true;        // progress ik pēc ~64 KB
      break;
    }
    case 'E':
      if (otaState != 1) { otaFail(8); return; }
      if (otaOff != otaSize) { otaFail(5); return; }
      if (!Update.end()) {                                  // pārbauda SHA-256 un programmas attēlu
        Serial.printf("OTA: pārbaude neizdevās (%s)\n", Update.errorString());
        otaState = 3; otaErr = 6; otaNotify = true;
        return;
      }
      otaState = 2; otaNotify = true;
      Serial.println("OTA: gatavs, plate pārstartēsies");
      break;
    case 'A':
      if (otaState == 1) Update.abort();
      otaState = 0; otaErr = 0; otaNotify = true;
      break;
  }
}

// ---------------------------------------------------------------- braucienu žurnāls
// /trips.bin: galvene (4 B 'E3TR' + 4 B žurnāla id) + TRIP_N ieraksti riņķī; vieta = (seq-1) % TRIP_N
const char *TRIP_FILE = "/trips.bin";
bool     tripsOk = false;
uint32_t logId = 0;
uint16_t lastSeq = 0;
bool     tripOpen = false;
TripRec  cur;
uint32_t tripStartMs = 0, tripEndOdo = 0, tripIdleMs = 0, stillSince = 0, tripCkOdo = 0, tripCkMs = 0;
uint8_t  tripMaxTemp = 0, tripFlags = 0;
uint16_t syncNext = 0;                 // nākamais sūtāmais brauciens (0 = nesūta)
struct NoClock { uint16_t seq; uint32_t startMs; };
NoClock  noClock[8];                   // šīs ieslēgšanas braucieni bez datuma – labosim, kad telefons iedos laiku
uint8_t  noClockN = 0;

bool tripIo(uint16_t seq, TripRec *r, bool write) {
  if (!tripsOk || !seq) return false;
  File f = LittleFS.open(TRIP_FILE, write ? "r+" : "r");
  if (!f) return false;
  bool ok = f.seek(8 + (uint32_t)((seq - 1) % TRIP_N) * sizeof(TripRec));
  if (ok) ok = write ? f.write((const uint8_t *)r, sizeof(TripRec)) == sizeof(TripRec)
                     : f.read((uint8_t *)r, sizeof(TripRec)) == sizeof(TripRec);
  f.close();
  return ok && (write || r->seq == seq);
}
void tripsCreate() {
  File f = LittleFS.open(TRIP_FILE, "w");
  if (!f) return;
  logId = (uint32_t)random(1, 0x7FFFFFFF);
  uint8_t hdr[8] = { 'E', '3', 'T', 'R' };
  memcpy(hdr + 4, &logId, 4);
  f.write(hdr, 8);
  uint8_t zero[sizeof(TripRec)] = { 0 };
  for (int i = 0; i < TRIP_N; i++) f.write(zero, sizeof(zero));
  f.close();
  lastSeq = 0;
}
void tripsBegin() {
  tripsOk = LittleFS.begin(true);
  if (!tripsOk) { Serial.println("LittleFS nav – braucienu žurnāls izslēgts (Partition Scheme ar SPIFFS?)"); return; }
  File f = LittleFS.open(TRIP_FILE, "r");
  uint8_t hdr[8] = { 0 };
  bool good = f && f.size() == 8 + TRIP_N * sizeof(TripRec) && f.read(hdr, 8) == 8 && !memcmp(hdr, "E3TR", 4);
  if (good) {
    memcpy(&logId, hdr + 4, 4);
    TripRec r;
    for (int i = 0; i < TRIP_N; i++)
      if (f.read((uint8_t *)&r, sizeof(r)) == sizeof(r) && r.seq && (uint16_t)(r.seq - lastSeq) < 0x8000) lastSeq = r.seq;
  }
  if (f) f.close();
  if (!good) tripsCreate();
  Serial.printf("Braucienu žurnāls: %u braucieni (id %08lx)\n", lastSeq, (unsigned long)logId);
}

void tripFill() {
  uint32_t m = (tripOpen ? cfg.odoM : tripEndOdo) - tripStartOdo;
  if (m > 0xFFFFFF) m = 0xFFFFFF;
  cur.m[0] = m & 0xFF; cur.m[1] = (m >> 8) & 0xFF; cur.m[2] = (m >> 16) & 0xFF;
  cur.driveSec = (uint16_t)std::min<uint32_t>(tripDriveMs / 1000, 0xFFFF);
  cur.idleMin = (uint8_t)std::min<uint32_t>(tripIdleMs / 60000, 255);
  cur.maxSpeed = tripMaxSpeed;
  cur.maxRpm50 = (uint8_t)std::min<uint32_t>((tripMaxRpm + 25) / 50, 255);
  cur.maxTemp = tripMaxTemp;
  cur.minVbat = tripMinVbat;
  cur.fuel10ml = 0;         // vēlāk – sprauslas signāls
  cur.flags = tripFlags | (tripOpen ? 4 : 0);
}
bool tripWorthy() { return (cfg.odoM - tripStartOdo) >= 200 || tripDriveMs >= 60000; }
void tripSave() {
  tripFill();
  if (tripIo(cur.seq, &cur, true)) {
    if (cur.seq != lastSeq) { lastSeq = cur.seq; }
    pending |= P_SEC;
  }
  tripCkOdo = cfg.odoM; tripCkMs = millis();
}
void tripStart() {
  tripOpen = true;
  memset(&cur, 0, sizeof(cur));
  cur.seq = (uint16_t)(lastSeq + 1);
  if (!cur.seq) cur.seq = 1;
  cur.epoch = nowEpoch();
  tripStartMs = millis();
  if (!cur.epoch && noClockN < 8) noClock[noClockN++] = { cur.seq, tripStartMs };
  tripStartOdo = tripEndOdo = tripCkOdo = cfg.odoM;
  tripDriveMs = tripIdleMs = 0; tripMaxRpm = 0; tripMaxSpeed = 0; tripMaxTemp = 0; tripFlags = 0;
  tripMinVbat = 0;
  tripCkMs = tripStartMs;
  pending |= P_TRIP;
}
// idleTail = cik ms no beigām bija tikai gaidīšana (nepieskaita stāvēšanai)
void tripClose(uint32_t idleTail) {
  if (!tripOpen) return;
  tripIdleMs = tripIdleMs > idleTail ? tripIdleMs - idleTail : 0;
  bool keep = tripWorthy() || cur.seq == lastSeq;     // īsu neieraksta, ja vēl nav ierakstīts
  tripEndOdo = cfg.odoM;
  tripOpen = false;
  if (keep) { tripSave(); syncNext = cur.seq; pending |= P_TRIPS; }   // gala ierakstu uzreiz uz telefonu
  pending |= P_TRIP;
  Serial.printf("Brauciens %u %s\n", cur.seq, keep ? "saglabāts" : "par īsu – neieraksta");
}
// izsauc ik ciklu ar dt ms
void tripUpdate(uint32_t dt) {
  uint32_t now = millis();
  bool moving = srcSpeed > 0, engine = srcRpm > 400;
  if (!tripOpen) {
    if (powerOn && (moving || engine)) tripStart();
    else return;
  }
  if (moving || engine) stillSince = 0;
  else if (!stillSince) stillSince = now;
  if (moving) tripDriveMs += dt; else tripIdleMs += dt;
  if (srcRpm > tripMaxRpm) tripMaxRpm = srcRpm;
  if (srcSpeed > tripMaxSpeed) tripMaxSpeed = srcSpeed;
  uint8_t tb = tempByte();
  if (tb > tripMaxTemp) tripMaxTemp = tb;
  uint8_t vb = vbatByte();
  if (vb && (!tripMinVbat || vb < tripMinVbat)) tripMinVbat = vb;
  // iedarbināšanas kritumu (tā beidzas ~2 s pēc brauciena sākuma) pieskaitām braucienam
  if (crankNew) {
    crankNew = false;
    uint8_t cb = (uint8_t)constrain((crankMv + 50) / 100, 1, 255);
    if (now - crankEndMs < 60000 && (!tripMinVbat || cb < tripMinVbat)) tripMinVbat = cb;
  }
  if (tState == 1) tripFlags |= 1;
  if (tState == 2) tripFlags |= 2;
  if (stillSince && now - stillSince >= TRIP_END_MS) { tripClose(now - stillSince); stillSince = 0; return; }
  // starpsaglabāšana, lai, pazūdot strāvai, nepazūd viss brauciens
  if (tripWorthy() && (cfg.odoM - tripCkOdo >= 2000 || now - tripCkMs >= 300000UL || cur.seq != lastSeq)) tripSave();
}
// telefons iedeva pulksteni: salabojam šīs ieslēgšanas braucienus bez datuma
void tripFixClock(uint32_t epochBaseNow) {
  if (tripOpen && !cur.epoch) cur.epoch = epochBaseNow + tripStartMs / 1000;
  for (int i = 0; i < noClockN; i++) {
    TripRec r;
    if (tripIo(noClock[i].seq, &r, false) && !r.epoch) {
      r.epoch = epochBaseNow + noClock[i].startMs / 1000;
      tripIo(r.seq, &r, true);
    }
  }
  noClockN = 0;
}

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

#if CONFIG_IDF_TARGET_ESP32S3
// Gaismas (Kl. 58) no TCA9555 ik pēc 100 ms. Ja mikroshēma neatbild, paliek pēdējais
// zināmais stāvoklis un mēģina reizi 2 s, lai kopnes kļūda nebremzē LED un impulsus.
bool readLights() {
  static bool on = false, ok = true;
  static uint32_t next = 0;
  uint32_t now = millis();
  if ((int32_t)(now - next) < 0) return on;
  Wire.beginTransmission(TCA_ADDR);
  Wire.write((uint8_t)0x00);                   // ieeju reģistrs, ports 0
  bool good = Wire.endTransmission(false) == 0 && Wire.requestFrom(TCA_ADDR, (size_t)1) == 1;
  if (good) on = Wire.read() & TCA_KL58;       // augsts = gaismas ieslēgtas
  if (good != ok) { ok = good; Serial.println(ok ? "TCA9555 atbild" : "TCA9555 neatbild – gaismu ieeja nestrādā"); }
  next = now + (good ? 100 : 2000);
  return on;
}
#else
bool readLights() { return digitalRead(PIN_LIGHTS) == LOW; }
#endif

void measureInputs() {
  static uint32_t lastRpm = 0, lastSpd = 0, lastSim = 0, spdPulses = 0;
  uint32_t now = millis();

  portENTER_CRITICAL(&isrMux);
  uint32_t p = distPulses;
  distPulses = 0;
  portEXIT_CRITICAL(&isrMux);
  rawPulses += p;
  if (cfg.src == 1 && powerOn) {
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

  lightsOn = readLights();
  srcRpm = cfg.src ? inRpm : simRpm;
  srcSpeed = cfg.src ? inSpeed : simSpeed;

  tripUpdate(dts);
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
#if CONFIG_IDF_TARGET_ESP32S3
  // Pirmais bits aiziet līdz ķēdes galam: U10 (O8..O1), U3, U2 (LED8..LED1).
  // U3: bits 0 LED9, 1 OIL SERVICE, 2 INSPECTION – tāda pati secība kā maskā.
  digitalWrite(PIN_SR_RCK, LOW);
  shiftOut(PIN_SR_SER, PIN_SR_SRCK, MSBFIRST, 0);
  shiftOut(PIN_SR_SER, PIN_SR_SRCK, MSBFIRST, (uint8_t)((mask >> 8) & 0x07));
  shiftOut(PIN_SR_SER, PIN_SR_SRCK, MSBFIRST, (uint8_t)(mask & 0xFF));
  digitalWrite(PIN_SR_RCK, HIGH);
#else
  digitalWrite(PIN_LATCH, LOW);
  shiftOut(PIN_DATA, PIN_CLOCK, MSBFIRST, (uint8_t)(mask & 0xFF));
  digitalWrite(PIN_LATCH, HIGH);
  digitalWrite(PIN_LED9, (mask >> 8) & 1);
#endif
  curLeds = mask;
}

bool isNight() { return cfg.lightMode == 0 ? lightsOn : cfg.lightMode == 2; }

void setDuty(uint32_t duty) {
  if (duty == curDuty) return;
  curDuty = duty;
  ledcWrite(PIN_OE, 256 - duty);     // kodolā 4.x pilns diapazons 0..256, OE inversa
}

void render() {
  if (!powerOn) {                    // aizdedze izslēgta: +5VS nav, LED tumši
    if (anim) endAnim();
    curRpm = srcRpm;
    return;
  }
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
  bool preview = previewUntil && (int32_t)(previewUntil - now) > 0 && srcSpeed == 0;
  bool shiftOn = false;
  if (!anim && preview && pi >= 0) {
    mask = shiftMask(previewRpm, pi);
    shiftOn = true;
  } else if (!anim) {
    if (pi >= 0 && rpm >= cfg.prof[pi].start) { mask = shiftMask(rpm, pi); shiftOn = true; }
    else if (cfg.siShow == 0 || (int32_t)(siShowUntil - now) > 0) mask = siMask();
  }

  // temperatūra: trauksme svarīgāka par visu, brīdinājums aizstāj servisa rādījumu
  bool tAlarm = tState == 2 && tcfg.led, tWarn = tState == 1 && tcfg.led;
  if (tAlarm) { uint32_t ph = now % 1000; mask = (ph < 110 || (ph >= 220 && ph < 330)) ? ALL_LEDS : 0; }
  else if (tWarn && !anim && !shiftOn) mask = ((now / 600) % 2) ? RED_LEDS : 0;
  // OTA: josla pildās līdz ar saņemto daļu
  if (otaState == 1 && otaSize) {
    uint32_t k = (uint32_t)((uint64_t)otaOff * 9 / otaSize);
    mask = (uint16_t)((1u << k) - 1);
    if (k < 9 && (now / 250) % 2) mask |= (uint16_t)(1u << k);
  }

  uint32_t duty = (uint32_t)(isNight() ? cfg.nightPct : cfg.dayPct) * 256 / 100;
  if (tAlarm && duty < 154) duty = 154;      // trauksmi rāda vismaz 60 % spilgti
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
      if (!DEV_BUILD) cfg.src = 1;          // pārdošanas platei vienmēr panelis
      savedOdo = cfg.odoM;
      if (prefs.getBytesLength("hist") == sizeof(hist)) prefs.getBytes("hist", &hist, sizeof(hist));
      if (hist.head >= HIST_N || hist.count > HIST_N) memset(&hist, 0, sizeof(hist));
      return;
    }
  }
  Serial.println("Iestatījumi nav atrasti – lieto noklusētos");
  prefs.clear();            // notīra arī vecās versijas datus
  setDefaults();
  if (!DEV_BUILD) cfg.src = 1;
  saveNow();
}

void addHistory(uint8_t what, uint32_t epoch, uint32_t odoM) {
  hist.e[hist.head] = { what, epoch, odoM };
  hist.head = (hist.head + 1) % HIST_N;
  if (hist.count < HIST_N) hist.count++;
  saveHist();
  histSendIdx = 0;
  pending |= P_HIST | P_MISC;
}

// ---------------------------------------------------------------- komandas
void reject(char cmd, uint8_t code) {
  rejectedCmds++;
  errCmd = cmd;
  errCode = code;
  pending |= P_ERR | P_SEC;
  static const char *why[] = { "", "nezināma", "tikai izstrādei", "nepareizi dati", "telefonu limits" };
  Serial.printf("Komanda noraidīta: %c (%s)\n", cmd, why[code < 5 ? code : 0]);
}

bool isDevCmd(char c) { return c && strchr("pvkIFuB", c) != nullptr; }
bool pairOpen() { return knownBonds.empty() || (pairUntil && (int32_t)(pairUntil - millis()) > 0); }
void openPairing() { pairUntil = millis() + PAIR_WINDOW_MS; pending |= P_SEC; Serial.println("Telefona pievienošana atvērta uz 2 min"); }
void forgetPhones() {
  BTStatus st = bleSec.deleteAllBonds();
  knownBonds.clear();
  dropAllAt = millis() + 400;              // ļaujam aiziet atbildei, tad atvienojam
  pending |= P_SEC;
  Serial.printf("Visi telefoni aizmirsti: %s\n", st ? "OK" : st.toString());
}

void factoryReset() {
  prefs.clear();
  setDefaults();
  tempDefaults();
  saveTemp();
  vbatDefaults();
  saveVbat();
  tripOpen = false;
  if (tripsOk) tripsCreate();          // jauns žurnāla id – telefons sāks jaunu vēsturi
  if (!DEV_BUILD) cfg.src = 1;
  memset(&hist, 0, sizeof(hist));
  saveHist();
  saveNow();
  tripStartOdo = tripEndOdo = 0; tripDriveMs = 0; tripMaxRpm = 0; tripMaxSpeed = 0; tripMaxTemp = 0;
  pending |= P_ALL;
  Serial.println("Rūpnīcas iestatījumi atjaunoti (PIN un telefoni paliek)");
}

// usb = komanda no USB Serial Monitor (fiziska piekļuve), citādi no Bluetooth
void handleCmd(const char *c, bool usb) {
  char cmd = c[0];
  if (!cmd) return;
  if (isDevCmd(cmd) && !(DEV_BUILD || usb)) { reject(cmd, 2); return; }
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
        tripFixClock(epochBase);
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
        tripCkOdo += m;
        markDirty();
      }
      break;
    case 'z':
      if (slot) {
        uint32_t e = (na >= 2 && a[1] > 0) ? (uint32_t)a[1] : nowEpoch();
        cfg.svc[a[0]].doneOdoM = cfg.odoM - (uint32_t)clampLL(a[2], 0, 200000000);
        cfg.svc[a[0]].doneEpoch = e;
        addHistory(a[0] < 2 ? 100 + a[0] : cfg.svc[a[0]].type, e, cfg.svc[a[0]].doneOdoM);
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
      if (slot && na >= 2) {
        cfg.svc[a[0]].doneEpoch = (uint32_t)clampLL(a[1], 0, 0xFFFFFFFFLL);
        // v7: metri kopš tā brīža. Serviss var būt arī pirms plates uzstādīšanas – tad doneOdoM
        // "iet apkārt nullei", un starpība odoM - doneOdoM (uint32) tik un tā ir pareiza.
        if (na >= 3) cfg.svc[a[0]].doneOdoM = cfg.odoM - (uint32_t)clampLL(a[2], 0, 200000000);
        showSi(); markDirty(); pending |= P_SVC0 << a[0]; }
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
    case 'j':                              // beigt braucienu (ieraksta žurnālā) un sākt no jauna
      tripClose(0);
      tripStartOdo = tripEndOdo = cfg.odoM; tripDriveMs = tripIdleMs = 0; tripMaxRpm = 0; tripMaxSpeed = 0; tripMaxTemp = 0;
      stillSince = 0;
      pending |= P_TRIP;
      break;
    case 'c':
      if (na == 0) { tcfg.n = 0; }
      else if (na == 1) {
        if (a[0] >= 0 && a[0] < tcfg.n) { for (int k = a[0]; k < tcfg.n - 1; k++) tcfg.pt[k] = tcfg.pt[k + 1]; tcfg.n--; }
      } else if (a[0] >= 1 && a[0] <= 20000 && a[1] >= -40 && a[1] <= 150) {
        int k = 0;
        while (k < tcfg.n && llabs((long long)tcfg.pt[k].mv - a[0]) > 100) k++;   // tuvu esošu aizstāj
        if (k == tcfg.n) {
          if (tcfg.n == MAX_CAL) { reject(cmd, 3); return; }
          tcfg.n++;
        }
        tcfg.pt[k] = { (uint16_t)a[0], (int16_t)a[1] };
        sortCal();
      } else { reject(cmd, 3); return; }
      saveTemp(); pending |= P_CAL | P_TEMP;
      break;
    case 'e':
      if (na == 3 && a[0] >= 60 && a[0] <= 130 && a[1] > a[0] && a[1] <= 140) {
        tcfg.warn = (uint8_t)a[0]; tcfg.alarm = (uint8_t)a[1]; tcfg.led = a[2] ? 1 : 0;
        saveTemp(); pending |= P_TEMP;
      } else reject(cmd, 3);
      break;
    case 'u': simTempMv = (uint16_t)clampLL(a[0], 0, 20000); pending |= P_TEMP; break;
    case 'B': simVbatMv = (uint16_t)clampLL(a[0], 0, 20000); pending |= P_VBAT; break;
    case 'N':                              // N12450 = multimetrs tagad rāda 12,45 V; N = bez kalibrācijas
      if (na == 0) vcfg.calMv = 0;
      else if (na == 1 && a[0] >= 5000 && a[0] <= 20000 && vbatRaw >= 3000) vcfg.calMv = (int16_t)clampLL(a[0] - lroundf(vbatRaw), -2000, 2000);
      else { reject(cmd, 3); return; }
      if (vbatRaw >= 3000) vbatMv = vbatRaw + vcfg.calMv;
      saveVbat(); pending |= P_VBAT;
      break;
    case 'n':
      if (na == 3 && a[0] >= 100 && a[0] < a[1] && a[1] < a[2] && a[1] <= 145 && a[2] <= 170) {
        vcfg.low = (uint8_t)a[0]; vcfg.charge = (uint8_t)a[1]; vcfg.over = (uint8_t)a[2];
        saveVbat(); pending |= P_VBAT;
      } else reject(cmd, 3);
      break;
    case 'h':
      if (lastSeq) {
        uint16_t from = (uint16_t)clampLL(a[0], 0, 65535) + 1;
        uint16_t oldest = lastSeq > TRIP_N ? lastSeq - TRIP_N + 1 : 1;
        if ((uint16_t)(lastSeq - from) >= 0x8000) from = lastSeq + 1;      // telefonam jau viss ir
        else if ((uint16_t)(from - oldest) >= 0x8000) from = oldest;     // vecākie jau pārrakstīti
        syncNext = from;
        if ((uint16_t)(lastSeq - syncNext) < 0x8000) pending |= P_TRIPS;
      }
      break;
    case 'W': saveNow(); break;
    case 'w':
      if (na && a[0] > 0) { previewRpm = (uint16_t)clampLL(a[0], 0, 12000); previewUntil = millis() + 1500; }
      else previewUntil = 0;
      break;
    case 'Q': openPairing(); break;
    case 'U': forgetPhones(); break;
    case 'F': factoryReset(); break;
    default:
      reject(cmd, 1);
      return;
  }
}

// Tikai no USB: PIN un telefoni
void handleUsb(const char *c) {
  if (!strcmp(c, "#pin")) { Serial.printf("Bluetooth PIN: %06lu\n", (unsigned long)pinCode); return; }
  if (!strncmp(c, "#pin", 4)) {
    long v = strtol(c + 4, nullptr, 10);
    if (strlen(c + 4) == 6 && v >= 0 && v <= 999999) {
      pinCode = (uint32_t)v;
      secPrefs.putUInt("pin", pinCode);
      bleSec.setStaticPassKey(pinCode);
      Serial.printf("Jauns PIN %06lu – stāsies spēkā pēc pārstartēšanas\n", (unsigned long)pinCode);
    } else Serial.println("PIN jābūt 6 cipariem, piem. #pin123456");
    return;
  }
  if (!strcmp(c, "#pair")) { openPairing(); return; }
  if (!strcmp(c, "#forget")) { forgetPhones(); return; }
  Serial.println("USB komandas: #pin, #pin123456, #pair, #forget");
}

void readSerial() {
  static char buf[24];
  static uint8_t len = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (len) { buf[len] = 0; if (buf[0] == '#') handleUsb(buf); else handleCmd(buf, true); len = 0; }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = ch;
    }
  }
}

// ---------------------------------------------------------------- Bluetooth
void loadPin() {
  secPrefs.begin("e30sec", false);
  pinCode = secPrefs.getUInt("pin", 0xFFFFFFFF);
  if (pinCode > 999999) {
    pinCode = (uint32_t)random(100000, 1000000);   // aparatūras RNG, katrai platei savs
    secPrefs.putUInt("pin", pinCode);
  }
  Serial.printf("Bluetooth PIN: %06lu\n", (unsigned long)pinCode);
}

void setupBle() {
  BTStatus s = BLE.begin("E30-SI");
  if (!s) { Serial.printf("BLE neizdevās: %s\n", s.toString()); return; }

  // PIN pārī savienošana: plate "rāda" PIN (uzlīme), telefons to ievada
  bleSec = BLE.getSecurity();
  bleSec.setStaticPassKey(pinCode);
  bleSec.setIOCapability(BLEIOCapability::DisplayOnly);
  bleSec.setAuthenticationMode(true, true, true);   // bonding, MITM, Secure Connections
  bleSec.onAuthenticationComplete([](const BLEConnInfo &conn, bool ok) {
    AuthEvt e = { conn.getHandle(), (uint8_t)(ok ? 1 : 0) };
    xQueueSend(authQueue, &e, 0);                 // apstrādājam loop()
  });
  knownBonds = bleSec.getBondedDevices();

  bleServer = BLE.createServer();
  bleServer.onConnect([](BLEServer &srv, const BLEConnInfo &conn) {
    Serial.printf("Telefons pieslēdzās (MTU %d)\n", conn.getMTU());
  });
  bleServer.onDisconnect([](BLEServer &srv, const BLEConnInfo &conn, uint8_t reason) {
    Serial.printf("Telefons atvienojās (0x%02x)\n", reason);
    BLE.startAdvertising();
  });

  BLEService svc = bleServer.createService(SVC_UUID);

  // Abām īpašībām vajag PIN pārī savienotu (šifrētu) savienojumu
  cmdChr = svc.createCharacteristic(CMD_UUID, BLEProperty::Write | BLEProperty::WriteNR, BLEPermission::WriteAuthenticated);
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

  stateChr = svc.createCharacteristic(STATE_UUID, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadAuthenticated);
  stateChr.setDescription("Stavoklis");
  uint8_t zero[20] = { 0 };
  zero[0] = 'L';
  stateChr.setValue(zero, sizeof(zero));

  // v6: programmas atjaunināšana – arī tikai ar PIN
  otaChr = svc.createCharacteristic(OTA_UUID, BLEProperty::Write, BLEPermission::WriteAuthenticated);
  otaChr.setDescription("Atjauninajums");
  otaChr.onWrite([](BLECharacteristic &chr, const BLEConnInfo &conn) {
    size_t len = 0;
    const uint8_t *data = chr.getValue(&len);
    if (data && len) otaWrite(data, len);
  });

  s = bleServer.start();
  if (!s) { Serial.printf("Serveris neizdevās: %s\n", s.toString()); return; }

  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(SVC_UUID);
  s = adv.start();
  bleOk = true;
  Serial.printf("Bluetooth: %s, nosaukums E30-SI, telefoni %u/%d\n", s ? "gatavs" : "kļūda", (unsigned)knownBonds.size(), MAX_BONDS);
}

// Jaunus telefonus pieņem tikai pievienošanas logā; savienojumus bez PIN pārtrauc
void checkSecurity() {
  if (!bleOk) return;
  uint32_t now = millis();
  AuthEvt e;
  while (xQueueReceive(authQueue, &e, 0) == pdTRUE) {
    if (!e.ok) { Serial.println("Pārī savienošana neizdevās (nepareizs PIN?)"); continue; }
    bool open = pairOpen();
    for (const BTAddress &a : bleSec.getBondedDevices()) {
      if (std::find(knownBonds.begin(), knownBonds.end(), a) != knownBonds.end()) continue;
      if (open && knownBonds.size() < MAX_BONDS) {
        knownBonds.push_back(a);
        Serial.printf("Jauns telefons pievienots (%u/%d)\n", (unsigned)knownBonds.size(), MAX_BONDS);
      } else {
        bleSec.deleteBond(a);
        bleServer.disconnect(e.handle);
        if (open) reject('+', 4);
        Serial.println(open ? "Jauns telefons noraidīts – telefonu limits" : "Jauns telefons noraidīts – pievienošanas logs slēgts");
      }
      pending |= P_SEC;
    }
  }

  if (dropAllAt && (int32_t)(now - dropAllAt) >= 0) {
    dropAllAt = 0;
    for (const BLEConnInfo &c : bleServer.getConnections()) bleServer.disconnect(c.getHandle());
    openPairing();                             // lai uzreiz var pievienot savu telefonu no jauna
  }

  static uint32_t lastChk = 0;
  static uint16_t seenH[4] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };
  static uint32_t seenT[4];
  if (now - lastChk >= 1000) {
    lastChk = now;
    uint16_t nh[4] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };
    uint32_t nt[4] = { 0 };
    int n = 0;
    for (const BLEConnInfo &c : bleServer.getConnections()) {
      if (c.isEncrypted() || n >= 4) continue;
      uint16_t h = c.getHandle();
      uint32_t t = now;
      for (int i = 0; i < 4; i++) if (seenH[i] == h) t = seenT[i];
      if (now - t > AUTH_TIMEOUT_MS) { bleServer.disconnect(h); Serial.println("Savienojums bez PIN pārtraukts"); continue; }
      nh[n] = h; nt[n] = t; n++;
    }
    memcpy(seenH, nh, sizeof(nh)); memcpy(seenT, nt, sizeof(nt));
    bool open = pairOpen();
    if (open != pairWasOpen) { pairWasOpen = open; pending |= P_SEC; }
  }
}

void sendPkt(const void *pkt, size_t n) {
  if (stateChr.getSubscribedCount() > 0) stateChr.notify((const uint8_t *)pkt, n);
}

// Katrā ciklā ne vairāk kā viena pakete – lai BLE rinda nepārpildās
void publish() {
  if (pending & P_ERR) {
    pending &= ~P_ERR;
    ErrPkt e = { 'E', errCmd, errCode };
    sendPkt(&e, sizeof(e));
    return;
  }
  if (pending & P_SEC) {
    pending &= ~P_SEC;
    uint32_t now = millis();
    uint32_t left = knownBonds.empty() ? 255 : (pairOpen() ? (pairUntil - now + 999) / 1000 : 0);
    SecPkt x = { 'X', FW_VER, DEV_BUILD, 1, (uint8_t)(left > 255 ? 255 : left),
                 (uint8_t)knownBonds.size(), MAX_BONDS, rejectedCmds, now / 1000, tripsOk ? logId : 0, lastSeq };
    sendPkt(&x, sizeof(x));
    return;
  }
  if (pending & P_OTA) {
    pending &= ~P_OTA;
    uint16_t mtu = 0;
    for (const BLEConnInfo &c : bleServer.getConnections()) { mtu = c.getMTU(); break; }
    OtaPkt o = { 'O', otaState, otaErr, otaOff, mtu };
    sendPkt(&o, sizeof(o));
    return;
  }
  if (pending & P_VBAT) {
    pending &= ~P_VBAT;
    VbatPkt b = { 'B', (uint16_t)(vbatMv < 0 ? 0 : std::min(vbatMv, 65535.0f)), crankMv, vcfg.calMv,
                  vState, vFault, vcfg.low, vcfg.charge, vcfg.over, (uint8_t)(engineOn ? 1 : 0) };
    sendPkt(&b, sizeof(b));
    return;
  }
  if (pending & P_TEMP) {
    pending &= ~P_TEMP;
    TempPkt k = { 'K', tempC10, (uint16_t)(tempMv < 0 ? 0 : std::min(tempMv, 65535.0f)), tState, tFault, tcfg.n, tcfg.warn, tcfg.alarm, tcfg.led };
    sendPkt(&k, sizeof(k));
    return;
  }
  if (pending & P_CAL) {
    pending &= ~P_CAL;
    CalPkt z;
    memset(&z, 0, sizeof(z));
    z.t = 'Z'; z.n = tcfg.n;
    memcpy(z.pt, tcfg.pt, sizeof(z.pt));
    sendPkt(&z, sizeof(z));
    return;
  }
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

  if (pending & P_TRIPS) {
    TripRecPkt r;
    r.t = 'R';
    bool sent = false;
    while ((uint16_t)(lastSeq - syncNext) < 0x8000 && !sent) {     // syncNext <= lastSeq
      uint16_t s = syncNext++;
      if (tripOpen && s == cur.seq) { tripFill(); r.r = cur; sent = true; }
      else if (tripIo(s, &r.r, false)) sent = true;
    }
    if (sent) { sendPkt(&r, sizeof(r)); return; }
    pending &= ~P_TRIPS;
  }

  uint32_t now = millis();
  static uint32_t lastTemp = 0;
  static int16_t lastTc = INT16_MIN;
  static float lastTmv = 0;
  if (now - lastTemp >= 500 && (tempC10 != lastTc || fabsf(tempMv - lastTmv) > 20 || now - lastTemp >= 3000)) {
    lastTemp = now; lastTc = tempC10; lastTmv = tempMv;
    pending |= P_TEMP;
  }
  static uint32_t lastVb = 0;
  static float lastVmv = 0;
  if (now - lastVb >= 500 && (fabsf(vbatMv - lastVmv) > 50 || now - lastVb >= 3000)) {
    lastVb = now; lastVmv = vbatMv;
    pending |= P_VBAT;
  }
  static uint32_t lastTrip = 0;
  static TripPkt lastT = {};
  if ((pending & P_TRIP) || now - lastTrip >= 1000) {
    TripPkt T = { 'T', (tripOpen ? cfg.odoM : tripEndOdo) - tripStartOdo, tripDriveMs / 1000, tripMaxRpm, tripMaxSpeed, tripMaxTemp };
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
  L.flags = (cfg.src ? 1 : 0) | (dirty ? 2 : 0) | (isNight() ? 4 : 0) | (clockValid ? 8 : 0) | (lightsOn ? 16 : 0) | (powerOn ? 0 : 32);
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

// ---------------------------------------------------------------- OTA cikls
void otaLoop() {
  uint32_t now = millis();
  if (otaNotify) { otaNotify = false; pending |= P_OTA; }
  if (otaState == 1 && now - otaLastMs > OTA_TIMEOUT_MS) { otaFail(7); Serial.println("OTA: noildze – atcelts"); }
  if (otaState == 2) {
    if (!otaRestartAt) {
      otaRestartAt = now + 1500;                          // lai telefons paspēj saņemt 'O' paketi
      if (dirty) saveNow();
      if (tripOpen && tripWorthy()) tripSave();
    } else if ((int32_t)(now - otaRestartAt) >= 0) {
      ESP.restart();
    }
  }
}
// Ja kodolā ieslēgta atgriešanās (rollback), jauno programmu apstiprinām tikai pēc 10 s darba ar Bluetooth.
// Ja tā pirms tam nokārās vai pārstartējās, palaižas iepriekšējā versija.
extern "C" bool verifyRollbackLater() { return true; }
void confirmFirmware() {
  static bool done = false;
  if (done || millis() < OTA_CONFIRM_MS) return;
  done = true;
  const esp_partition_t *run = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    if (bleOk) { esp_ota_mark_app_valid_cancel_rollback(); Serial.println("Jaunā programma apstiprināta"); }
    else { Serial.println("Bluetooth nestrādā – atgriežas iepriekšējā programma"); esp_ota_mark_app_invalid_rollback_and_reboot(); }
  }
}

// ---------------------------------------------------------------- setup/loop
// Ieslēdzot (SI platē – ieslēdzot aizdedzi): animācija un servisa rādījums
void bootShow() {
  static const uint8_t bootMap[4] = { 0, 1, 2, 4 };
  static const uint16_t bootLen[4] = { 0, 0, 2240, 2600 };
  uint8_t b = cfg.bootAnim < 4 ? cfg.bootAnim : 0;
  if (bootMap[b]) startAnim(bootMap[b], bootLen[b]);
  siShowUntil = millis() + 13000;
}

#if CONFIG_IDF_TARGET_ESP32S3
// Izeja, kas uzreiz ir vajadzīgajā līmenī (pinMode OUTPUT viens pats uz brīdi dotu LOW)
void outPin(int pin, int level) {
  pinMode(pin, INPUT);
  digitalWrite(pin, level);
  pinMode(pin, OUTPUT);
}
// Reģistru saturs pēc +5VS ieslēgšanas ir nejaušs, tāpēc secība ir svarīga
void setupOutputs() {
  outPin(PIN_OE, HIGH);
  outPin(PIN_G_OUT, HIGH);
  outPin(PIN_BRKLAMP, LOW);
  outPin(PIN_SR_SER, LOW);
  outPin(PIN_SR_SRCK, LOW);
  outPin(PIN_SR_RCK, LOW);
  outPin(PIN_EN_5VS, LOW);      // +5VS ieslēdz power5(), kad zināms aizdedzes stāvoklis
  ledcAttach(PIN_OE, 1000, 8);
  setDuty(0);
  powerOn = false;
}
void power5(bool on) {
  if (on) {
    setDuty(0);                 // ~G izslēgts, kamēr reģistros ir nejaušs saturs
    delay(2);                   // PWM pāriet uz jauno vērtību (periods 1 ms)
    digitalWrite(PIN_EN_5VS, HIGH);
    delay(20);                  // +5VS nostabilizējas
    setBar(0);
    portENTER_CRITICAL(&isrMux);
    rpmCount = 0;               // LM2903 ieslēgšanās impulsus neskaita
    portEXIT_CRITICAL(&isrMux);
  } else {
    setBar(0);
    setDuty(0);
    delay(2);
    digitalWrite(PIN_SR_RCK, LOW);
    digitalWrite(PIN_EN_5VS, LOW);
  }
  powerOn = on;
}
bool ignWanted() { return cfg.src == 0 || digitalRead(PIN_IGN) == LOW; }   // simulācijā vienmēr ieslēgts
void ignLoop() {
  static bool changing = false;
  static uint32_t since = 0;
  bool want = ignWanted();
  uint32_t now = millis();
  if (want == powerOn) { changing = false; return; }
  if (!changing) { changing = true; since = now; }
  if (now - since < (want ? IGN_ON_MS : IGN_OFF_MS)) return;
  changing = false;
  power5(want);
  if (want) {
    Serial.println("Aizdedze ieslēgta");
    bootShow();
    openPairing();              // auto plate ir pastāvīgi pie +30, tāpēc logu atver aizdedze
  } else {
    Serial.println("Aizdedze izslēgta");
    tripClose(now - since);
    if (dirty || cfg.odoM != savedOdo) saveNow();
  }
}
#else
void setupOutputs() {
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LATCH, OUTPUT);
  pinMode(PIN_LED9, OUTPUT);
  setBar(0);
  ledcAttach(PIN_OE, 1000, 8);
}
#endif

void setup() {
#if CONFIG_IDF_TARGET_ESP32S3 && ARDUINO_USB_MODE
  Serial.setTxBufferSize(2048);   // ziņas (arī PIN) sagaida, līdz atver Serial Monitor
  Serial.setTxTimeoutMs(0);       // ja dators USB nelasa, programma negaida
#endif
  Serial.begin(115200);
  setupOutputs();

  pinMode(PIN_DIST, INPUT_KIND);
  pinMode(PIN_RPM, INPUT_KIND);
#if CONFIG_IDF_TARGET_ESP32S3
  pinMode(PIN_IGN, INPUT);
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.setTimeOut(20);
#else
  pinMode(PIN_LIGHTS, INPUT_PULLUP);
#endif
  attachInterrupt(digitalPinToInterrupt(PIN_DIST), onDistPulse, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_RPM), onRpmPulse, FALLING);

  prefs.begin("e30si", false);
  loadConfig();
#if CONFIG_IDF_TARGET_ESP32S3
  if (ignWanted()) power5(true);
#endif
  loadTemp();
  loadVbat();
  tripStartOdo = tripEndOdo = cfg.odoM;
  loadPin();
  tripsBegin();

  cmdQueue = xQueueCreate(16, 24);
  authQueue = xQueueCreate(8, sizeof(AuthEvt));
  setupBle();
  pairUntil = millis() + PAIR_WINDOW_MS;     // ieslēdzot var pievienot jaunu telefonu
  pairWasOpen = true;

  if (powerOn) bootShow();
  Serial.printf("E30 SI v%d%s%s. Nobraukums %lu m. Komandu saraksts – faila sākumā.\n", FW_VER, BOARD_NAME, DEV_BUILD ? " (izstrādes)" : "", (unsigned long)cfg.odoM);
}

void loop() {
  char buf[24];
  while (xQueueReceive(cmdQueue, buf, 0) == pdTRUE) handleCmd(buf, false);
  readSerial();
  checkSecurity();
#if CONFIG_IDF_TARGET_ESP32S3
  ignLoop();
#endif
  measureInputs();
  measureTemp();
  measureVbat();
  otaLoop();
  confirmFirmware();
  render();
  if (dirty && millis() - dirtyAt > 2000) saveNow();
  publish();
  delay(10);
}
