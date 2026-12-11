# Drošība

## Ko sargājam

- **Plates iestatījumus un servisa vēsturi** no svešiem telefoniem. Bluetooth sniedzas 10–30 m, tātad arī uz stāvvietu.
- **Kilometrus un vēsturi** no "piegriešanas", piemēram, pirms auto pārdošanas.
- **Plates programmu** no kopēšanas un viltotām platēm, kad sāksim pārdot.
- **Lietotni** no viltotas versijas.

## Izdarīts v4

| Kas | Kā |
|---|---|
| Bluetooth tikai ar PIN | LE Secure Connections ar MITM aizsardzību. Katrai platei savs nejaušs 6 ciparu PIN, kas glabājas plates atmiņā un uzlīmē uz plates. Bez PIN nevar ne nolasīt, ne mainīt. |
| Telefons tiek atcerēts | Bonding: PIN jāievada tikai pirmo reizi. Var pievienot līdz 3 telefoniem. |
| Jaunu telefonu var pievienot tikai noteiktā brīdī | 2 min pēc aizdedzes ieslēgšanas vai 2 min pēc "Pievienot vēl vienu telefonu" no jau pievienota telefona. Kamēr platei nav neviena telefona, var pievienot jebkurā brīdī. |
| Svešs nevar aizņemt plati | Savienojumu bez PIN plate pārtrauc pēc 30 s. |
| Izstrādes komandas nav pārdošanas platēm | Simulācija, +km, signālu avots un rūpnīcas iestatījumi darbojas tikai, ja programma kompilēta ar `DEV_BUILD 1` (maketplate), vai no USB. Pārdošanas platēm `DEV_BUILD 0`, tāpēc no telefona kilometrus pielikt nevar. |
| Izstrādātāja režīms lietotnē | Tikai paslēpj pogas, tā nav aizsardzība. Īstā robeža ir platē (skat. iepriekšējo rindu). |
| Lietotnes lapa | Content-Security-Policy: lapa nevar ielādēt svešus skriptus un nevar sūtīt datus uz internetu. Atļauti tikai Google fonti un pašas lapas manifests un ikonas (APK/instalēšanai). |

PIN redzams USB Serial Monitor pēc ieslēgšanas, kā arī ar komandu `#pin`. Ar `#pin123456` to var nomainīt. Rūpnīcā PIN uzdrukāsim uz plates uzlīmes, baltajā S/N + PIN laukā.

## Izdarīts v6

| Kas | Kā |
|---|---|
| Atjaunināšana tikai ar PIN | OTA īpašībai vajag MITM autentificētu (PIN) savienojumu, tāpat kā komandām. |
| Atjaunināšana tikai stāvot | Plate sāk OTA tikai tad, ja apgriezieni un ātrums ir 0. |
| Bojāts fails netiek palaists | Plate pārbauda SHA-256 un ESP32 programmas attēlu, pirms to iestata startam. Ja kaut kas nesakrīt, paliek vecā programma. |
| Atgriešanās | Ja kodolā ieslēgta atgriešanās (rollback), jauno programmu apstiprina tikai pēc 10 s darba ar Bluetooth. |

OTA vēl nav parakstīts: ar PIN pievienots telefons var ielādēt jebkuru programmu. Prototipiem tas der, pārdošanas platēm skat. 6. punktu zemāk.

## Pirms pārdošanas (ESP32-S3 plate)

eFuse iestatījumi ir **neatgriezeniski**, tāpēc tos dara tikai gatavām pārdošanas platēm, nevis prototipam.

1. **Flash encryption (release)**: nolasot flash atmiņu, programma ir šifrēta un nav nokopējama.
2. **Secure Boot v2**: plate palaiž tikai ar mūsu atslēgu parakstītu programmu.
3. **Secure download mode, JTAG izslēgts**: pa USB nevar nolasīt atmiņu.
4. **NVS šifrēšana**: PIN un telefonu atslēgas glabājas šifrētas.
5. **Oriģinālas plates pārbaude**: eFuse ir HMAC atslēga, lietotne uzdod izaicinājumu, plate atbild. Viltota plate atbildi nezina.
6. **OTA atjauninājumi**: tikai parakstīti, ar atgriešanos uz iepriekšējo versiju, ja jaunā nestartē.
7. **USB komandas** (`#pin` u.c.) pārdošanas platēm tikai servisa režīmā.

Parakstīšanas atslēgu glabā drošā vietā ar rezerves kopiju. Ja to pazaudē, OTA atjauninājumus vairs nevarēs izlaist.

Aparatūrā izmaiņas nevajag. Vienīgais, ko pārbaudīt: miega strāva uz +30 (mērķis zem 1 mA).

## Kods un lietotne

- Repozitorijs pašlaik ir **publisks**, tāpēc kods ir redzams visiem. Ieteikums: padarīt to privātu un lietotni izvietot Cloudflare Pages.
- PIN un atslēgas nekad nav kodā.

## Zināmie ierobežojumi

- **iPhone** neatbalsta Web Bluetooth: vajag Bluefy pārlūku vai vēlāk īstu lietotni.
- **Windows un Mac** Chrome PIN logu var nerādīt. Tad plate vispirms jāsavieno pārī sistēmas Bluetooth iestatījumos.
- Ja platē telefoni aizmirsti, telefonā arī jāaizmirst E30-SI (Android → Bluetooth → E30-SI → Aizmirst).
- Prototipā fiziska piekļuve USB ļauj visu. To ierobežo eFuse soļi iepriekš.
