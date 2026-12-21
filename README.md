# E30 SI

Lietotne un ESP32 programma paša būvētai BMW E30 servisa intervāla (SI) platei ar Bluetooth.

- `index.html` – lietotne v7. Darbojas Chrome pārlūkā (Android, Windows, Mac), jo izmanto Web Bluetooth.
- `firmware/si_ble_app/` – ESP32 programma v7 (Arduino IDE, esp32 kodols 4.x). Viens fails maketplatei ("ESP32 Dev Module") un SI platei ("ESP32S3 Dev Module").
  Partition Scheme ar OTA un SPIFFS: maketplatei "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)",
  ESP32-S3 platei (8 MB) "8M with spiffs (3MB APP/1.5MB SPIFFS)". SPIFFS daļā glabājas braucienu žurnāls.
- `DROSIBA.md` – drošība: kas izdarīts un kas vēl jādara pirms pārdošanas.

## Pirmā savienošana (v4)

1. Ielādē platē `si_ble_app.ino`, atver Serial Monitor (115200) un pieraksti `Bluetooth PIN: ……`.
2. Lietotnē „Savienot”, izvēlies E30-SI un ievadi PIN. Telefons to atcerēsies.
3. Vēl vienu telefonu var pievienot 2 min pēc ieslēgšanas (SI platē – arī pēc aizdedzes ieslēgšanas) vai ar
   „Pievienot vēl vienu telefonu” sadaļā Iestatījumi. Pirmo telefonu vispirms atvieno – plate vienlaikus savienojas ar vienu.

## Cilnes lietotājam (lietotne 7.0)

- **Savienošana** – viena karte visām situācijām: pirmā reize (3 soļi), PIN, kļūda ar padomu, meklēšana. Ja savienojums pazūd,
  lietotne pati mēģina no jauna ~3 min. Ja Chrome ļauj atcerēties ierīces (`getDevices`), savienojas, tikko atverot.
  Bez savienojuma rāda pēdējos datus ar laiku (glabājas tikai šajā telefonā); mainīt tad nevar.
- **Pirmā iestatīšana** – dzinējs, odometrs, pēdējā eļļas maiņa un inspekcija. Piedāvā, kamēr platē nav odometra.
- **Auto** – E30 stila apgriezienu mērītājs, servisa LED, ātrums, odometrs, nākamais serviss, šis brauciens.
  Ekrāns neizdziest, kamēr dzinējs strādā.
- **Serviss** – eļļas maiņa, inspekcija (rāda arī panelis) un divi atgādinājumi, steidzamākais augšā. Izdarītu var atzīmēt ar citu
  datumu un odometru. Vēsture.
- **Gaismas** – pārslēgšanas gaisma (Sports / Eko) ar izmēģinājumu, izskats zem „Pielāgot izskatu”, spilgtums, animācijas.
- **Iestatījumi** – sakļautas sadaļas: Auto (dzinējs, odometrs, ātruma pieskaņošana ar GPS), Telefoni, Par lietotni.
- Android poga „Atpakaļ” aizver atvērto lapu, tad atgriež uz Auto. Lietotne atveras arī bez interneta (`sw.js`, vispirms vienmēr jaunākā versija).

## Temperatūra un braucieni (v5)

- Plate mēra dzesēšanas šķidruma devēja līniju (ST1 14) – to pašu, ko paneļa rādītājs. Grādos pārvērš pēc
  2–4 kalibrēšanas punktiem (Iestatījumi → Temperatūra). Maketplatē ieeja GPIO34 – testam der potenciometrs 3,3 V–GND.
- Brīdinājums (noklus. 105 °C): uz plates lēni mirgo 3 sarkanie LED, lietotnē dzeltena josla.
  Trauksme (noklus. 112 °C): visa josla dubultzibšņos, lietotnē sarkana josla, skaņa, vibrācija un paziņojums.
  Atslēdzas 3 °C zem robežas.
- Brauciens sākas, kad auto kustas vai dzinējs griežas, beidzas pēc 5 min stāvēšanas ar izslēgtu dzinēju vai ar
  „Sākt no jauna”. Plate glabā pēdējos 200, telefons – visu vēsturi (pa mēnešiem, CSV eksports).

## Akumulators un atjaunināšana (v6)

- Plate mēra +30 (ST1 7) caur dalītāju 1M/220k: ESP32-S3 platē GPIO1, maketplatē GPIO35.
  Mēra aiz aizsardzības diodes, tāpēc Iestatījumi → Akumulators → „Kalibrēt pēc multimetra” (komanda `N`).
- Brīdinājumi (robežas maināmas, komanda `n`): zem 12,0 V ar izslēgtu dzinēju (10 s), zem 13,0 V, kad dzinējs
  griežas ilgāk par 20 s (10 s), virs 15,0 V (5 s). Histerēze 0,2 V.
- Iedarbinot plate pieraksta zemāko spriegumu (labi ≥ 10,0 V, vājš akumulators < 9,6 V). Braucienu žurnālā –
  zemākais spriegums braucienā, ieskaitot iedarbināšanu.
- OTA: Arduino IDE → Sketch → Export Compiled Binary, lietotnē Iestatījumi → „Plates programmas atjaunināšana”,
  izvēlas `si_ble_app.ino.bin`. Tikai ar PIN pievienots telefons, tikai stāvot ar izslēgtu dzinēju.
  Plate pārbauda SHA-256, LED josla rāda progresu, beigās plate pārstartējas. Ja kodolā ieslēgta atgriešanās
  (rollback), jaunā programma jāapstiprina 10 s laikā ar strādājošu Bluetooth, citādi palaižas iepriekšējā.
- Pirmo reizi uz OTA shēmu jāpāriet ar USB vadu (Partition Scheme maiņa). Nobraukums, PIN un iestatījumi paliek
  (NVS), braucienu žurnāls sākas no jauna.
- Paketes: `B` akumulators (mV, iedarbinot mV, kalibrācija, stāvoklis, kļūda, robežas, dzinējs),
  `O` atjaunināšana (stāvoklis, kļūda, saņemtie baiti, MTU). OTA īpašība `e30a0004-…`: `B`+izmērs+SHA-256,
  `D`+nobīde+dati, `E`, `A`. Sīkāk – `si_ble_app.ino` sākumā.

## SI plate ar ESP32-S3 (v7)

- **v6 un vecākas versijas SI platē nelādēt** – tur ir maketplates kājas.
- Arduino IDE: plate "ESP32S3 Dev Module", USB CDC On Boot: Enabled, USB Mode: Hardware CDC and JTAG,
  Flash Size: 8MB, PSRAM: Disabled, Partition Scheme: "8M with spiffs (3MB APP/1.5MB SPIFFS)".
- Darbojas tas pats, kas maketplatē, plus OIL SERVICE / INSPECTION spuldzes. Gaismas (Kl. 58) lasa caur TCA9555.
- Aizdedze (+15, ST1 13): izslēdzot pēc 1 s beidzas brauciens, dati saglabājas, LED un +5VS izslēdzas. Bluetooth paliek.
  Signālu avotā „Panelis” bez 12 V uz ST1 13 LED nedeg; avotā „simulācija” aizdedzi neskatās.
- Vēl nav: miegs (patēriņš stāvot paliek liels), CAN, J5 ieejas un izejas, RTC.

## Izstrādātāja režīms

Iestatījumi → Par lietotni: 7 reizes pieskaries rindai „Lietotne”. Parādās cilne **Dev** un augšā poga **DEV**.

- **DEV** poga pārslēdz lietotāja skatu – tieši to, ko redz pircējs.
- **Demo plate** – virtuāla plate pārlūkā, lai lietotni pieslīpētu bez ESP32.
- Signālu avots, simulācija, ieejas, komandu rinda un Bluetooth žurnāls.
- **Funkcijas** – katrai funkcijai norādīts, vai to redz lietotājs. Jaunas funkcijas sākumā ir `dev`
  (redzamas tikai ar violetu svītrotu malu), kad gatavas – `FEATURES` sarakstā `index.html` nomaini uz `user`.

Plates programmā izstrādes komandas atļauj `DEV_BUILD 1` (maketplatei). Pārdošanas platēm kompilē ar `DEV_BUILD 0`.

## Servisa LED

Zaļie – atlikušais intervāls (katrs ≈ 20 %), dzeltenais – laiks servisam,
sarkanie – nokavēts par 1000 / 2000 / 3000 km vai 1 / 2 / 3 mēnešiem.

## Maketa ieejas

Impulss = savienojums ar GND: GPIO32 apgriezieni, GPIO33 attāluma impulsi, GPIO27 gaismas.
Temperatūra: GPIO34 (analogā, 0–3,3 V).

Komandu un pakešu apraksts ir `si_ble_app.ino` faila sākumā.
