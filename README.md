# E30 SI

Lietotne un ESP32 programma paša būvētai BMW E30 servisa intervāla (SI) platei ar Bluetooth.

- `index.html` – lietotne. Darbojas Chrome pārlūkā (Android, Windows, Mac), jo izmanto Web Bluetooth.
- `firmware/si_ble_app/` – ESP32 programma v3 (Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x).

## Cilnes

- **Auto** – E30 stila apgriezienu mērītājs ar adatu, servisa LED un uzrakstiem OIL SERVICE / INSPECTION,
  ātrums, odometrs un šī brauciena statistika.
- **Serviss** – servisa grāmatiņa: eļļas maiņa un inspekcija (rāda paneļa SI LED) un divi atgādinājumi
  (tehniskā apskate, OCTA, bremžu šķidrums u.c.). Intervāli pēc km un/vai mēnešiem, „Izdarīts šodien”,
  vēsture ar datumiem un auto odometra km.
- **Gaismas** – pārslēgšanas indikators ar profiliem Sports / Eko, apgriezienu skalu ar priekšskatījumu,
  līkni, signālu, tempu un limitētāju; dzinēja izvēle; dienas un nakts spilgtums (auto pēc gaismām);
  efekti – LED pārbaude, Knight Rider, starta gaismas, elpošana, pārnesumu demo; animācija, ieslēdzot aizdedzi.
- **Darbnīca** – signālu avots (simulācija / panelis), simulācija, ieeju diagnostika,
  impulsu uz km kalibrēšana braucienā ar telefona GPS, plates informācija.

Izmaiņas tiek nosūtītas uzreiz; plate tās saglabā 2 s pēc pēdējās izmaiņas.

## Servisa LED

Zaļie – atlikušais intervāls (katrs ≈ 20 %), dzeltenais – laiks servisam,
sarkanie – nokavēts par 1000 / 2000 / 3000 km vai 1 / 2 / 3 mēnešiem.

## Maketa ieejas

Impulss = savienojums ar GND: GPIO32 apgriezieni, GPIO33 attāluma impulsi, GPIO27 gaismas.

Komandu un pakešu apraksts ir `si_ble_app.ino` faila sākumā.
