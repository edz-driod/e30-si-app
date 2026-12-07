# E30 SI

Lietotne un ESP32 programma paša būvētai BMW E30 servisa intervāla (SI) platei ar Bluetooth.

- `index.html` – lietotne v5. Darbojas Chrome pārlūkā (Android, Windows, Mac), jo izmanto Web Bluetooth.
- `firmware/si_ble_app/` – ESP32 programma v5 (Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x,
  Partition Scheme ar SPIFFS – noklusētā der, tur glabājas braucienu žurnāls).
- `DROSIBA.md` – drošība: kas izdarīts un kas vēl jādara pirms pārdošanas.

## Pirmā savienošana (v4)

1. Ielādē platē `si_ble_app.ino`, atver Serial Monitor (115200) un pieraksti `Bluetooth PIN: ……`.
2. Lietotnē „Savienot”, izvēlies E30-SI un ievadi PIN. Telefons to atcerēsies.
3. Vēl vienu telefonu var pievienot 2 min pēc ieslēgšanas vai ar „Pievienot vēl vienu telefonu” sadaļā Iestatījumi.

## Cilnes lietotājam

- **Auto** – E30 stila apgriezienu mērītājs ar adatu, servisa LED un uzrakstiem OIL SERVICE / INSPECTION,
  ātrums, odometrs un šī brauciena statistika.
- **Serviss** – servisa grāmatiņa: eļļas maiņa un inspekcija (rāda paneļa SI LED) un divi atgādinājumi
  (tehniskā apskate, OCTA, bremžu šķidrums u.c.). Intervāli pēc km un/vai mēnešiem, „Izdarīts šodien”,
  vēsture ar datumiem un auto odometra km.
- **Gaismas** – pārslēgšanas indikators ar profiliem Sports / Eko, apgriezienu skalu ar priekšskatījumu,
  līkni, signālu, tempu un limitētāju; dzinēja izvēle; dienas un nakts spilgtums (auto pēc gaismām);
  efekti; animācija, ieslēdzot aizdedzi.
- **Iestatījumi** – telefoni un drošība, temperatūra (kalibrēšana, brīdinājuma un trauksmes robežas),
  kalibrēšana (impulsi uz km, arī ar telefona GPS), par lietotni.

## Temperatūra un braucieni (v5)

- Plate mēra dzesēšanas šķidruma devēja līniju (ST1 14) – to pašu, ko paneļa rādītājs. Grādos pārvērš pēc
  2–4 kalibrēšanas punktiem (Iestatījumi → Temperatūra). Maketplatē ieeja GPIO34 – testam der potenciometrs 3,3 V–GND.
- Brīdinājums (noklus. 105 °C): uz plates lēni mirgo 3 sarkanie LED, lietotnē dzeltena josla.
  Trauksme (noklus. 112 °C): visa josla dubultzibšņos, lietotnē sarkana josla, skaņa, vibrācija un paziņojums.
  Atslēdzas 3 °C zem robežas.
- Brauciens sākas, kad auto kustas vai dzinējs griežas, beidzas pēc 5 min stāvēšanas ar izslēgtu dzinēju vai ar
  „Sākt no jauna”. Plate glabā pēdējos 200, telefons – visu vēsturi (pa mēnešiem, CSV eksports).

## Izstrādātāja režīms

Iestatījumos 7 reizes pieskaries rindai „Lietotne v4.0”. Parādās cilne **Dev** un augšā poga **DEV**.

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
