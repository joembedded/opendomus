# XIAO SAMD21 am OD-Bus

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../../../ausgangsbasis/opendomus-od-bus/LICENSE)

Der Sketch ist ein einzelner Testknoten mit der werkseitigen Kurzadresse `0`. Am [Businterface](../../../kicad/od_xiao_samd21/README.md) liegen D6/TX und D7/RX auf SERCOM4 mit 9.600 Baud und 8N1. Der USB-Port des XIAO dient zum Flashen und zur Diagnose.

**[Eigene Sensoren und Aktoren einbinden](../../../docus/opendomus_arduino_sensoren_aktoren.md)** führt vom simulierten Servo zu Analogeingang, GPIO, Impulszähler und Dallas DS18B20. Im Auslieferungszustand bleiben alle Hardwarebeispiele abgeschaltet.

## Ausprobieren

In PowerShell vom Projektverzeichnis aus starten.

```powershell
.\code\terminal\od_term.exe 8 3
```

Tab startet den Vollscan. F2 zeigt die gefundenen MAC-Adressen. Zum manuellen Testen jeweils die Eingabe mit Enter abschließen. Das [Terminal](../../terminal/od_term_de.md) ergänzt bei regulären Anfragen drei Nullbytes, rund 10 ms Pause, das Startzeichen, den optionalen Tag und CR. Die Tabelle zeigt den Antworttext vor dem Tag.

| Eingabe | Erwartete Antwort |
| --- | --- |
| `?I` oder `0I0` | `>0I0,XIAO-SAMD21-ODB,V0.3` |
| `0I1` | `>0I1,<16 Hexziffern>,P0.3` |
| `0I2` | `>0I2,3,12` |
| `#b21e6cdbe1900666I` | Wie `0I0`, sofern die MAC zum Knoten passt |
| `0I3` bis `0I9` | `>0E,2` auch bei `?`, reserviert |

Für einen wiederholbaren Einzelknotentest das Terminal mit Esc schließen. Der Test benötigt Python mit `pyserial` und einen Adapter, der das Echo und beim Break ein Nullbyte liefert.

```powershell
python .\code\arduino\xiao_samd21_test\test_bus.py COM8
```

Der Test benötigt die Werkseinstellungen. Mit `--settings` am Ende testet er zusätzlich Schreibzugriffe auf einen einzelnen Testknoten. Er prüft vorher, dass U3 bis U19 leer sind, und stellt die Ausgangswerte wieder her. Dabei schreibt er in den Flash. Die zusätzliche Option `--x-demo` prüft die LED, Servo 1 und Kanal 3. Mit `--x-demo --usb COM5` prüft er zusätzlich den Startzustand nach Reset, die Schalter `v` und `c`, die empfangenen Kommandos und die Servo-Meldungen. Vor diesem Test den Knoten mit `!` neu starten. Den USB-Monitor dafür schließen. Die X-Tests nur mit der RAM-Demo ohne angeschlossenen Aktor ausführen. Die Messwerttests erwarten den unveränderten Demo-Modus.

Vor dem ersten Ergebnis nach Neustart liefert `0D0` den Fehler `>0E,20`, auch nach einer abgebrochenen ersten Messung. Eine passende Folgeanfrage beendet den bisherigen Auftrag. Der letzte vollständige Datensatz bleibt im Puffer. `0D1` bis `0D9` liefern `>0E,2`. Nach `0M1` liest `0D0` die gespeicherten Werte. Dafür mindestens drei Prüfbytes verwenden.

## Parameter aus dem eigenen Arduino-Code

Die [U-Parameter](../../../docus/opendomus_user_einstellungen_kommando_u.md) sind über das globale Objekt `settings` zugänglich. `settings.begin()` lädt in `setup()` die 20 Einträge. Nach diesem Aufruf können eigene Funktionen auf die Werte zugreifen.

```cpp
// Example for an application-specific calibration routine
const char *coefficient = settings.read(3);
if (coefficient && !*coefficient) {
    if (settings.write(3, "-0.125") != Settings::Ok) {
        Serial.println("Calibration write failed");
    }
}
```

`read(index)` liefert einen Zeiger auf einen internen nullterminierten String, bei ungültigem Index `nullptr`. Den Wert vor der nächsten Änderung bei Bedarf kopieren. `write(index, value)` liefert `Settings::Ok`, `Settings::Invalid` oder `Settings::StorageError`. Die gleichen Wertebereiche wie auf dem Bus gelten auch lokal. Lokale Aufrufe benötigen keinen Bus-Tag. Änderungen von U0 bis U2 gelten sofort. Nur zwischen Transaktionen aus dem Hauptprogramm schreiben. Identische Werte verursachen keinen Flash-Zugriff. Reset erhält die Werte, ein neuer Upload kann sie zurücksetzen.

## Messungen

Im [OD-Terminal](../../terminal/od_term_de.md#messkommandos-am-xiao-ausprobieren) bei Werkseinstellungen mit `od_term.exe 8 3` starten. `0M` eingeben und Enter drücken. Nach der Ankündigung folgen automatisch acht Zufallswerte. `0D` liest denselben Satz erneut. Der [Schnelltest für M, R, S und D](../../../docus/opendomus_mess_kommandos_mrsd.md#schnelltest-am-xiao-über-com8) erklärt auch die stille Messung und Messreihen. Programme 0 bis 8 benötigen etwa 900 ms, Programm 9 etwa 100 ms.

Alle Programme teilen sich **ein flüchtiges Register für höchstens zehn Werte**. Jede abgeschlossene Messung mit `M`, `S` oder `R` ersetzt den gesamten Datensatz. `0D` und `0D0` lesen ihn unabhängig vom Programm. Bei `R` zählt die Zahl hinter `D` die verbleibenden Messungen. In [UserSensors.h](UserSensors.h) legt `plan()` für jedes Programm Feldzahl und Wartezeit fest. `DemoValues` ist die Anzahl der Testwerte pro Satz (Standard 8). [Measurements.h](Measurements.h) übernimmt die zeitliche Steuerung. Der gemeinsame Puffer belegt 224 Byte RAM. Empfangs- und Sendepuffer haben zusätzlich je 224 Byte. Der vollständige Antwortframe einschließlich Tag und CR muss in den Sendepuffer passen.

**Abbruch testen.** `0R9,99` absenden. Am leeren Prompt `$` drücken oder `0T` mit Enter senden. `>0T` bestätigt den Stopp. `0D` liest den letzten vollständigen Satz. Auch eine andere passende Anfrage ersetzt den Auftrag. Der XIAO hört in den Sendepausen weiter zu und wartet vor automatischen Daten mindestens 50 ms Busruhe. Siehe [ODB-Vertrag](../../../docus/protocol_contract.md#4-empfang-und-abbruch).

## Freie Aktorbefehle mit X

Der Anwendung gehört der gesamte Inhalt nach `X`. In [UserX.h](UserX.h) lässt sich `handleX` ersetzen. Der [Rahmen X](../../../docus/opendomus_aktoren_kommando_x.md) prüft jeden vorhandenen Tag. `handleX(bytes, payload, broadcast, out, capacity)` bestimmt die Mindestlänge pro Funktion. Die RAM-Demo akzeptiert `0XLED=1` ohne Tag und `?XServo1=63` ab `U1` Prüfbytes (ab Werk 3). `?XServo1=63` und die Abfrage `0XServo1` liefern bei Adresse 0 beide `>0XServo1=63`. Zum Ausprobieren mit `od_term.exe 8 12` zuerst `0X,3,63` senden und anschließend mit `0X3` lesen. Der Testknoten speichert die 63 Prozent bis zur nächsten Änderung oder zum Neustart im RAM. Bei geöffnetem USB-Monitor auf COM5 und eingeschaltetem Protokoll (`v`) erscheint beim Setzen `[12345 ms] Servo 3 (simulated) set to 63%` mit aktuellem Zeitstempel. Ein Lesezugriff löst keine Stellmeldung aus. Es läuft kein Servo-Treiber. Kanal 3 erfordert mindestens `max(2,U2)` Prüfbytes, lehnt Broadcasts mit `E,2` ab und liefert für andere Kanäle bei Einzeladressierung `E,2`. Unbekannte Befehlsfamilien liefern bei Einzeladressierung `E,1` und bleiben bei `?` still.

## Schlaf und USB-Diagnose

Nach 30 Zeichenzeiten ohne Aktivität (31,25 ms) verwirft der Knoten Teilframes. Er geht in Ruhe, sobald keine Antwort und keine Messung mehr ausstehen. Ein beliebiges empfangenes Byte weckt ihn. Bei offenem USB-Monitor auf COM5 mit 115.200 Baud stehen acht Einzelzeichen zur Verfügung. Der Knoten bearbeitet sie in der nächsten Busruhe.

Öffne COM5 mit einem seriellen Monitor und aktiviertem DTR. Im Standardmodus erscheint nach etwa 150 ms `OpenDomus XIAO ready. Press h for help or ? for status.` Sendet das Terminal sofort ein Kommando, erhält es direkt dessen Antwort. Bei unbekannten Tasten wie `z` meldet der Sketch `Unknown key 'z' (0x7A). Press h for help.` Steuerzeichen zeigt er hexadezimal an. CR und LF werden ignoriert. Für einen schnellen Verbindungstest `h` senden. Im Arduino-Monitor die Eingabe mit Enter abschicken. Die OD-Kommandos gehören weiterhin auf COM8.

| Zeichen | Wirkung |
| --- | --- |
| `h` | Kurzhilfe anzeigen |
| `v` | Gesamtes Protokoll ein- oder ausschalten. Nach Reset gilt `rx=off log=off`. Beim ersten Einschalten gilt `rx=on log=on`. |
| `c` | Bei aktivem Protokoll nur die RX-Zeilen ein- oder ausblenden |
| `t` | Einmal STANDBY testen. Nach 250 ms trennt sich USB. Mit einer OD-Anfrage wecken und COM5 erneut öffnen. |
| `?` | MAC, Modus, Protokollschalter (`rx`, `log`) und Zähler für Aufwachvorgänge, Antworten, Scan-Pulse und UART-Fehler ausgeben |
| `d` | Schlaf simulieren und CPU laufen lassen (Startwert für das Debuggen) |
| `s` | Echten IDLE-Schlaf per WFI einschalten |
| `!` | CPU neu starten, gespeicherte Einstellungen behalten und den Messwertpuffer leeren |

Bei `log=off` bleiben die Begrüßung und direkte Antworten auf USB-Tasten verfügbar. Alle Meldungen mit Zeitstempel sind aus. `v` aktiviert die Anzeige von Befehlen, Meldungen aus `logEvent()` und Schlafereignissen. `c` verändert bei laufendem Protokoll nur die Anzeige der Befehle. Die Auswahl bleibt beim Aus- und Einschalten mit `v` sowie beim erneuten Öffnen des Monitors bis zum Reset erhalten. Der Schalter `OD_COUNTER` hält den Prozessor zum laufenden Zählen wach und sperrt den STANDBY-Test. `v` protokolliert die logischen Übergänge in Simulation und IDLE. Der Zeitstempel stammt von `millis()` und misst die laufende Systemzeit. Während die Systemuhr ausgesetzt ist, zählt er die Schlafdauer nicht mit. Die Ausgabe des Weckzeitpunkts erfolgt erst bei Busruhe, damit der UART störungsfrei empfangen kann. `wakes` zählt Busaktivität nach einer Ruhephase. Auch USB kann die CPU in IDLE kurz wecken.

### Empfangene Kommandos prüfen

Öffne COM5 vor dem Senden mit aktiviertem DTR und sende nach dem Reset einmal `v`. Prüfe mit `?`, ob `rx=on log=on` angezeigt wird. Für jede vom Knoten angenommene Anfrage zeigt `RX` den vollständigen Frame ab `$` mit Ziel, Kommando, Parametern und gegebenenfalls dem empfangenen Tag. Weckbytes und abschließendes CR sind in der Anzeige weggelassen. Der Zeitstempel markiert die Verarbeitung der Anfrage. Der Sketch sendet die Diagnose erst in einer Buspause über USB.

```text
[12345 ms] RX $0X,3,63@XHOp5MKEZ96vgCB3
[12345 ms] Servo 3 (simulated) set to 63%
```

Auch ein angenommenes stilles `S` und ein Scan-Treffer erscheinen auf COM5. Anfragen an andere Knoten, Prüffehler, abgewiesene Befehle und ignorierte Broadcasts erzeugen keine RX-Zeile. Die Antwort oder Fehlernummer siehst du im OD-Terminal auf COM8. Mit `c` schaltest du nur die RX-Zeilen aus oder ein. Bei `rx=off log=on` bleiben Servo-Meldungen und Schlafdiagnose aktiv. Auch geschriebene `U`-Werte sind im Klartext sichtbar. Die Anzeige dient zum Testen. Beginnt bereits vor der Ausgabepause der nächste Frame, verwendet der Sketch den Empfangspuffer für die neue Anfrage.

### Automatischer Tiefschlaf

Beim Standard-Build startet der XIAO mit simuliertem Schlaf. Hat nach fünf Sekunden kein USB-Host das Gerät konfiguriert, wechselt er in den Dauerbetrieb mit STANDBY. Für erzwungenen Dauerbetrieb auch mit angeschlossenem PC `OD_SIMULATE_SLEEP` im Sketch auf `0` setzen und neu kompilieren. Dann ist USB ab der ersten Ruhephase getrennt. Zum erneuten Flashen den Bootloader durch doppelten Reset aufrufen.

Im Dauerbetrieb schaltet der Sketch bei Busruhe automatisch auf STANDBY. Der [Weckcode](BusStandby.h) lässt TX im Ruhezustand und benutzt D7/RX vorübergehend als asynchronen LOW-Interrupt. Der erste LOW-Pegel weckt den Chip. Fremde UART-Aktivität oder Störungen können deshalb ebenfalls wecken. Zum Wecken sendet das Terminal drei Nullbytes und lässt rund 10 ms Pause. Offene Messaufträge und Antworten verhindern den Tiefschlaf.

Für den Einzeltest mit `t` den USB-Monitor nach der Meldung schließen. Eine Sekunde warten, dann über COM8 etwa `0I1` senden. Der XIAO beantwortet die Anfrage und meldet USB bei Busruhe wieder an. In `?` zeigt `standbyWakes` die Zahl der Weckvorgänge aus STANDBY. Im Tiefschlaf selbst ist keine USB-Ausgabe möglich.

## Protokoll und Gerätekennung

* Für die [Arbitrierung](../../../docus/opendomus_busscan_arbitrierung.md) vergleicht der Knoten beide Grenzen einschließlich. Bei einem Treffer zieht er D6 nach 5,5 ms für 30 ms auf LOW. Das erzeugt HIGH auf ODB. Unmittelbare Textantworten beginnen frühestens nach 5,5 ms. Flash-Schreibvorgänge können die Antwort verzögern. Für Messdaten gelten die Zeiten des gewählten Programms.
* Die OD-MAC ist eine lokale Ableitung aus der [128-Bit-Seriennummer des SAMD21](https://www.microchip.com/content/dam/mchp/documents/MCU32/ProductDocuments/DataSheets/SAM-D21DA1-Family-Data-Sheet-DS40001882G.pdf#page=45). Die vier Wörter in Datenblattreihenfolge ergeben je vier Bytes, höchstwertiges Byte zuerst. BLAKE2s mit acht Ausgabebytes über diese 16 Binärbytes liefert die Kennung. Sie ist reproduzierbar, eine Kollision nach der Reduktion auf 64 Bit bleibt theoretisch möglich.
* [Identifikation](../../../docus/opendomus_identifikation_kommando_i.md) und Scan erlauben Anfragen ohne Tag oder mit 2 bis 16 Prüfbytes. Textantworten übernehmen die Prüflänge. Bei ungültigem Tag an die eigene Adresse folgt `E,10`, bei nicht dekodierbarem Tag mit drei Prüfbytes. Leere und mehrfache Prüffelder werden still verworfen.
* Empfang und Versand haben je **224 Byte** statischen RAM. Der Empfangspuffer fasst 223 Zeichen einschließlich `$` und optionalem Tag sowie das interne Nullzeichen. CR wird direkt verarbeitet. Bei Überlauf verwirft der Knoten den Teilframe und erkennt das nächste `$` sofort. Im Sendepuffer zählen auch CR und das abschließende Nullzeichen.
* `I2` zeigt die aktuell geladenen Werte von `U1` und `U2`, ab Werk 3 und 12.

## Bauen und hochladen

Für die [Seeed-Boardunterstützung](https://wiki.seeedstudio.com/Seeeduino-XIAO/) einmalig ausführen, sofern sie fehlt.

```powershell
$url = 'https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json'
arduino-cli core update-index --additional-urls $url
arduino-cli core install Seeeduino:samd@1.8.6 --additional-urls $url
```

Vom Projektverzeichnis aus bindet `--library .\code` den gemeinsamen Header [blake2s.h](../../blake2s.h) ein. Vor dem Hochladen den USB-Monitor schließen.

```powershell
$sketch = '.\code\arduino\xiao_samd21_test'
$board = 'Seeeduino:samd:seeed_XIAO_m0'
arduino-cli compile -b $board --library .\code $sketch
arduino-cli upload -b $board -p COM5 $sketch
```

Wenn COM5 nicht mehr reagiert, den XIAO zweimal kurz zurücksetzen. Mit `arduino-cli board list` den Bootloader-Port ermitteln und beim Upload einsetzen. Auf dem Testsystem war das COM9.
