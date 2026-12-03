# E30 SI lietotne

Lietotne BMW E30 servisa intervāla (SI) platei ar ESP32 un Bluetooth.

- `index.html` — lietotne. Darbojas Chrome pārlūkā (Android, Windows, Mac), jo izmanto Web Bluetooth.
- `firmware/si_ble_app/` — ESP32 programma v2 (Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x).

Lietotne pieslēdzas platei ar nosaukumu **E30-SI**. Četras cilnes:

- **Panelis** — LED joslas spogulis ar OIL SERVICE / INSPECTION, dzīvie dati (apgriezieni, ātrums, plates km),
  servisa kartītes (eļļa, inspekcija, AUX) ar atiestatīšanu un intervāla maiņu, pārslēgšanas gaisma un spilgtums.
- **Demo** — lampu tests, mirgošana, ping-pong, piepildīt/iztukšot, apgriezienu demo; simulēti apgriezieni,
  ātrums un nobraukums.
- **Iestatījumi** — servisa intervāli, pārslēgšanas gaisma (cilindri, josla/punkts, sākums/vidus/maksimums,
  mirgošana, pārsniegšana), 5 spilgtuma līmeņi, ieejas avots un impulsi uz km. Saglabā ar pogu.
- **Info** — versijas un LED nozīme.

Servisa LED: zaļie = atlikušais intervāls (katrs ≈ 20 %), dzeltenais = laiks servisam,
sarkanie = pārsniegts par 1000 / 2000 / 3000 km.

Maketa ieejas (impulss = savienojums ar GND): GPIO33 attāluma impulsi, GPIO32 apgriezieni.

Komandu un pakešu apraksts ir `si_ble_app.ino` faila sākumā.
