# E30 SI lietotne

Lietotne BMW E30 servisa intervāla (SI) platei ar ESP32 un Bluetooth.

- `index.html` — lietotne. Darbojas Chrome pārlūkā (Android, Windows, Mac), jo izmanto Web Bluetooth.
- `firmware/si_ble_app/` — ESP32 programma (Arduino IDE, plate "ESP32 Dev Module", esp32 kodols 4.x).

Lietotne pieslēdzas platei ar nosaukumu **E30-SI** un ļauj:
- iestatīt servisa joslu (0–9 LED),
- pārbaudīt shift light ar apgriezienu slīdni, demo un pārbaudes režīmu,
- mainīt shift light sākumu, maksimumu un spilgtumu.
