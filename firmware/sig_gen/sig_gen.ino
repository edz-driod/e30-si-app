/*
  E30 SI – signālu ģenerators otrajam ESP32
  Rada apgriezienu un attāluma impulsus, lai pārbaudītu SI plates ieejas bez auto.

  Slēgums (3 vadi):
    ģeneratora GPIO25  ->  SI plates GPIO32 (apgriezieni)
    ģeneratora GPIO26  ->  SI plates GPIO33 (attālums)
    ģeneratora GND     ->  SI plates GND
  Abiem ESP32 savs USB vads. SI lietotnē: Darbnīca -> Signālu avots -> Panelis.

  Serial Monitor (115200, "New Line"):
    r3000   apgriezieni           v90     ātrums km/h
    c6      cilindri (4/5/6/8)    k1000   impulsi uz km (tāpat kā lietotnē)
    d       demo brauciens        s       apturēt
*/

const int PIN_RPM  = 25;
const int PIN_DIST = 26;

// Pieņemts demo braucienam: Getrag 260, galvenais pārvads 3,73, riteņa apkārtmērs 1,9 m
const float GEARS[5] = { 3.83f, 2.20f, 1.40f, 1.00f, 0.81f };
const float FINAL = 3.73f;
const float CIRC_M = 1.9f;

int   rpm = 0, kmh = 0, cyl = 6;
long  ppk = 1000;
bool  demo = false;
uint32_t demoStart = 0;
uint32_t rpmHalfUs = 0, distHalfUs = 0;

void recalc() {
  float fr = rpm * cyl / 120.0f;            // impulsi sekundē: cilindri / 2 uz apgriezienu
  float fd = kmh * ppk / 3600.0f;
  rpmHalfUs  = fr > 0.5f ? (uint32_t)(500000.0f / fr) : 0;
  distHalfUs = fd > 0.5f ? (uint32_t)(500000.0f / fd) : 0;
}

float speedOf(float r, int gear) {          // km/h pie apgriezieniem r un pārnesuma gear (0..4)
  return r / (GEARS[gear] * FINAL) * CIRC_M * 0.06f;
}

void demoStep() {
  static uint32_t last = 0;
  if (!demo || millis() - last < 50) return;
  last = millis();
  float t = ((millis() - demoStart) % 29000) / 1000.0f;   // 29 s cikls
  float r, v;
  if (t < 3) { r = 850; v = 0; }                           // tukšgaita
  else if (t < 12) {                                       // 1.–3. pārnesums līdz 5500
    int g = (int)((t - 3) / 3);
    float k = (t - 3 - g * 3) / 3;
    float lo = g == 0 ? 1200 : 5500 * GEARS[g] / GEARS[g - 1];
    r = lo + (5500 - lo) * k;
    v = speedOf(r, g);
  } else if (t < 15) {                                     // 4. pārnesums
    float k = (t - 12) / 3;
    float lo = 5500 * GEARS[3] / GEARS[2];
    r = lo + (4300 - lo) * k;
    v = speedOf(r, 3);
  } else if (t < 23) {                                     // 5. pārnesums, 90 km/h
    v = 90;
    r = 90 / (CIRC_M * 0.06f) * GEARS[4] * FINAL;
  } else {                                                 // bremzēšana līdz 0
    float k = (t - 23) / 6;
    v = 90 * (1 - k);
    r = 850 + (90 / (CIRC_M * 0.06f) * GEARS[4] * FINAL - 850) * (1 - k);
  }
  rpm = (int)r;
  kmh = (int)v;
  recalc();
}

void handle(const char *c) {
  long n = atol(c + 1);
  switch (c[0]) {
    case 'r': rpm = constrain(n, 0, 9000); demo = false; break;
    case 'v': kmh = constrain(n, 0, 250); demo = false; break;
    case 'c': if (n == 4 || n == 5 || n == 6 || n == 8) cyl = n; break;
    case 'k': if (n > 0) ppk = n; break;
    case 'd': demo = true; demoStart = millis(); break;
    case 's': demo = false; rpm = 0; kmh = 0; break;
    default:  Serial.printf("Nezināma komanda: %s\n", c); return;
  }
  recalc();
  Serial.printf("apgr. %d (%d cil.), %d km/h (%ld imp./km)%s\n", rpm, cyl, kmh, ppk, demo ? ", demo" : "");
}

void readSerial() {
  static char buf[16];
  static uint8_t len = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { if (len) { buf[len] = 0; handle(buf); len = 0; } }
    else if (len < sizeof(buf) - 1) buf[len++] = ch;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RPM, OUTPUT);
  pinMode(PIN_DIST, OUTPUT);
  digitalWrite(PIN_RPM, HIGH);
  digitalWrite(PIN_DIST, HIGH);
  Serial.printf("Signālu ģenerators gatavs. Komandas: r3000, v90, c6, k1000, d, s\n");
}

void loop() {
  static uint32_t tR = 0, tD = 0;
  static bool sR = true, sD = true;
  uint32_t now = micros();
  if (rpmHalfUs && now - tR >= rpmHalfUs) {
    tR = (now - tR > 100000) ? now : tR + rpmHalfUs;
    sR = !sR; digitalWrite(PIN_RPM, sR);
  }
  if (distHalfUs && now - tD >= distHalfUs) {
    tD = (now - tD > 100000) ? now : tD + distHalfUs;
    sD = !sD; digitalWrite(PIN_DIST, sD);
  }
  readSerial();
  demoStep();
}
