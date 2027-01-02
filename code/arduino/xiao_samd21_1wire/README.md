# XIAO SAMD21 · Acht Temperaturkanäle am OpenDomus-Bus

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../../../ausgangsbasis/opendomus-od-bus/LICENSE)

Der [Sketch](xiao_samd21_1wire.ino) startet die Wandlung auf bis zu acht getrennten 1-Wire-Leitungen gleichzeitig. An jeder belegten Klemme sitzt genau ein Sensor. Die [Platinenanleitung](../../../kicad/od_xiao_samd21_1wire/README.md) beschreibt Anschluss und Pull-ups. DS18S20 und DS18B20 brauchen hier drei Adern. TMP1826 und TMP1827 können über SDQ versorgt werden.

## Messen am Einzelknoten

Im Projektverzeichnis das [OD-Terminal](../../terminal/od_term_de.md) mit zwölf Prüfbytes starten. Das reicht auch für die Konfiguration. COM8 gehört zum ODB-Adapter, USB am XIAO dient zum Hochladen.

```powershell
.\code\terminal\od_term.exe 8 12
```

Bei Kurzadresse `0` die folgenden Eingaben mit Enter abschicken. Das Terminal ergänzt Weckfolge, Rahmen und Prüfsumme. Die Beispiele zeigen Antworten ohne Prüffeld.

| Eingabe | Ergebnis |
| --- | --- |
| `0I` oder `0I0` | `>0I0,XIAO-SAMD21-1Wire8Chan,V0.3` |
| `0M` | Bei Werkseinstellung zunächst `>0W,8,900`, danach automatisch acht Felder in °C |
| `0S` oder `?S` | Start für Knoten 0 oder alle Knoten, ohne Antwort. Eine Sekunde warten. |
| `0D` | Letzten vollständigen Satz lesen, z. B. `>0D,,,,,17.625` bei `U3=16` |
| `0R,2` | Dreimal messen und automatisch als `D2`, `D1`, `D0` senden |
| `0T` | Laufende Messung oder Serie beenden |

Es gibt nur Programm 0. Die Endziffer 0 ist bei `M`, `S`, `R` und `D` optional. Eine neue gültige Anfrage an den Knoten bricht die laufende Messung ab. Ein zu frühes `0D` liefert dann den vorigen Satz oder vor dem ersten Ergebnis `E,20`. Siehe [Messkommandos](../../../docus/opendomus_mess_kommandos_mrsd.md).

## Belegung und Sensortyp einstellen

Jede Spalte entspricht einem festen Ausgabefeld. Für eine Maske die Werte der gewünschten Spalten addieren und dezimal ohne führende Nullen eingeben.

| Eingang | OW1 | OW2 | OW3 | OW4 | OW5 | OW6 | OW7 | OW8 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Pin | D1 | D2 | D3 | D4 | **D10** | D9 | D8 | D5 |
| Bit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| Wert | 1 | 2 | 4 | 8 | **16** | 32 | 64 | 128 |

- **U3** aktiviert die belegten Kanäle. Zulässig sind 1 bis 255. Ab Werk sind alle acht aktiv (`255`).
- **U4** setzt für jeden TMP1826/1827 ein Bit. Ein gelöschtes Bit steht für DS18S20/DS18B20. Zulässig sind 0 bis 255, ab Werk `0`. Bei deaktivierten Kanälen hat das Bit keine Wirkung.

| Bestückung | Belegung schreiben | Typen schreiben |
| --- | --- | --- |
| Nur DS18S20 an D10 | `0U3,16` | `0U4,0` |
| DS18S20 an D10 und TMP1827 an D1 | `0U3,17` | `0U4,1` |
| Acht TMP | `0U3,255` | `0U4,255` |
| Werkseinstellung | `0U3,255` | `0U4,0` |

Mit `0U3` und `0U4` die aktuellen Masken lesen. Jeder erfolgreiche Schreibzugriff bestätigt die gespeicherte Maske. Bei Adresse 0 liefern `?U3,123` und `?U3` jeweils `>0U3,123`. Für den einzelnen DS18S20 an D10 danach `0U3,16` setzen. Änderungen gelten ab der nächsten Messung und überstehen einen Reset. Ein Upload kann die Werte zurücksetzen. Ungültige Eingaben ergeben `E,12`. Für die übrigen [U-Parameter](../../../docus/opendomus_user_einstellungen_kommando_u.md) gelten die Vorgaben des Testknotens.

## Leere Felder und Fehler

Die Ausgabe endet am höchsten in `U3` aktivierten Kanal. Jede deaktivierte Position davor bleibt leer und zählt bei `W` mit. Nach dem Anstecken eines Sensors genügt eine neue Messung.

Mit Adresse 9, `9U3,16` und `9U4,0` liefert `9M` beispielsweise die folgenden Antworten. Die Prüffelder stammen vom Test mit zwölf Prüfbytes.

```text
>9W,5,900@NoMFpHcsavliBW6e
>9D,,,,,17.938@jlFcravxROQLIBqy
```

Die vier leeren Felder stehen für OW1 bis OW4. An OW5 sitzt der DS18S20 an D10. OW6 bis OW8 entfallen. `9S` mit anschließendem `9D` liefert dieselbe Feldanordnung. Ein Fehler auf OW5 belegt weiterhin das fünfte Feld.

| Feld | Ursache und Prüfung |
| --- | --- |
| `Err22` | Freigegebene Leitung LOW. Pull-up, Versorgung und möglichen Kurzschluss gegen GND prüfen. Ohne bestückten Pull-up ist der Pegel undefiniert. |
| `Err23` | Kein Präsenzimpuls oder nur Einsen im Leseblock. Verkabelung und Sensor prüfen. |
| `Err24`, `Err25` | Wert zu hoch bzw. zu niedrig. Der Decoder prüft −55 bis +125 °C bei Dallas und −55 bis +150 °C bei TI. Die Grenzen der jeweiligen Betriebsart beachten. |
| `Err26` | TMP meldet nach Ablauf der Wartezeit keinen neuen Wert. |
| `Err27` | CRC der ROM-Adresse oder des Scratchpads falsch. |
| `Err29` | Unbekannte Sensorfamilie oder falsche Zuordnung in U4. |
| `Err30` | Nur Nullen im Leseblock trotz freigegebener HIGH-Leitung oder ungültige DS18S20-Zähler. |
| `Err31` | TMP arbeitet außerhalb des unterstützten Einzelwandlungsmodus. |

Der Knoten übernimmt je Kanal den ersten erkannten Fehler und prüft bei jeder Messung neu. Die [gemeinsame Fehlerliste](../../../docus/protocol_contract.md#10-fehler) enthält auch Nummern für weitere Treiber.

## Ablauf

[ParallelWire.h](ParallelWire.h) schaltet die ausgewählten Pins auf PORTA gemeinsam zwischen LOW und hochohmigem Eingang um. [Measurements.h](Measurements.h) prüft vor jeder Wandlung die ROM-Adressen und sendet `Skip ROM` und `Convert T` gleichzeitig an alle passenden Sensoren. Während der Wandlung bleiben die Leitungen frei. Der ODB-Empfänger auf D6/D7 läuft weiter.

Bei mindestens einem als Dallas konfigurierten Eingang wartet der Knoten ab dem Startbefehl 800 ms. Bei reiner TMP-Belegung genügen 60 ms einschließlich achtfacher Mittelung. Dann liefert `M` direkt den Datenframe. `R` kündigt 900 bzw. 160 ms einschließlich Zeitreserve an.

**CRC-8 und Sensor-ID.** [ParallelWire.h](ParallelWire.h) überträgt die Bits. [Measurements.h](Measurements.h) liest vor jeder Wandlung mit `Read ROM` (`0x33`) die 64-Bit-ID des einzigen Sensors je Leitung. [Temperature.h](Temperature.h) prüft mit `checkBlock()` die CRC-8 der ROM-Adresse (acht Bytes einschließlich CRC) und des Scratchpads (neun Bytes einschließlich CRC). Ein CRC-Fehler ergibt `Err27` auf dem betroffenen Kanal. Der Sketch verwendet den Familiencode zur Typprüfung. Eine Suche nach mehreren IDs auf derselben Leitung ist bisher nicht implementiert.

Beim DS18S20 nutzt der Decoder die Zähler für die höhere Auflösung und beim DS18B20 berücksichtigt er die eingestellte Auflösung. Beim TMP setzt der Sketch den Einzelwandlungsmodus voraus und prüft das Datenbereit-Bit. Beide Formate von `TEMP_FMT` sind unterstützt. Die Ausgabe ist auf drei Nachkommastellen gerundet.

## Bauen und prüfen

Der Sketch verwendet den [Seeed-SAMD-Core](../xiao_samd21_test/README.md#bauen-und-hochladen) mit FlashStorage, den Arduino-USB-Stack und SERCOM4. Zusätzliche Sensorbibliotheken sind nicht erforderlich. Ohne USB-Host geht der Knoten nach der Startphase bei Busruhe in STANDBY. Die Weckfolge läuft über D7.

```powershell
$sketch = '.\code\arduino\xiao_samd21_1wire'
$board = 'Seeeduino:samd:seeed_XIAO_m0'
arduino-cli compile -b $board --library .\code $sketch
arduino-cli board list
arduino-cli upload -b $board -p COM5 --verify $sketch
```

Den USB-Port anpassen. Auf dem Testsystem war COM5 der laufende XIAO und COM9 der Bootloader. Für den Bustest das Terminal schließen. [test_1wire.py](test_1wire.py) benötigt Python mit pyserial, einen Knoten mit `U1=3`, `U2=12`, `U4=0` und nur einen Dallas-Sensor an OW5. Ohne `--address` gilt Adresse 0. Mit `--settings` schreibt der Test zusätzlich U3/U4 und stellt die vorherigen Masken wieder her.

```powershell
python .\code\arduino\xiao_samd21_1wire\test_1wire.py COM8 --address 9 --settings
```

[onewire_temperature.cpp](../../tests/onewire_temperature.cpp) prüft die ROM- und Temperaturauswertung aller vier Typen ohne Hardware. Der Test enthält auch eine fehlerhafte ROM-CRC und gezielt veränderte Scratchpad-Prüfsummen.

**Am Testknoten bestätigt** sind die Dallas-Messung mit einem DS18S20 an D10 (OW5), die Erkennung eines Kurzschlusses nach GND (`Err22`) und die Erkennung eines fehlenden Sensors bei bestücktem Pull-up (`Err23`).

## Softwareaufbau und eigene Kommandos

**Für eine neue, dauerhaft gespeicherte Einstellung ist ein freier U-Parameter der einfachste Weg.** Für eine eigene Aktion oder eine Abfrage mit selbst gewähltem Antwortformat ist `X` vorgesehen. Wenn du nur die Messwerte oder ihre Darstellung ändern willst, kannst du beide Parser unverändert lassen.

### Bibliotheken und Dateien

| Baustein | Aufgabe |
| --- | --- |
| Seeed-SAMD-Core (`Arduino.h`, `wiring_private.h`) | Zeitfunktionen, GPIO, USB, UART über SERCOM4 und Aufwecken über D7. Getestet mit Version 1.8.6. |
| `FlashStorage.h` aus dem Boardpaket | [Settings.cpp](Settings.cpp) speichert die U-Parameter abwechselnd in zwei Flash-Bereichen und prüft die Daten beim Zurücklesen. |
| [blake2s.h](../../blake2s.h) | Berechnet die ODB-Kennung aus der Seriennummer und die Prüffelder der Busframes. |
| [opendomus_version.h](../../opendomus_version.h) und [opendomus_errors.h](../../opendomus_errors.h) | Gemeinsame Versionsangabe und Fehlernummern. Diese beiden Header und `blake2s.h` findet der Build über `--library .\code`. |
| [ParallelWire.h](ParallelWire.h) und [Temperature.h](Temperature.h) | Eigener 1-Wire-Treiber für PORTA sowie Auswertung von Sensorfamilie, CRC-8 und Temperatur. `OneWire` und `DallasTemperature` brauchst du für diesen Sketch nicht zu installieren. |

Der [Hauptsketch](xiao_samd21_1wire.ino) verbindet die Bausteine. `setup()` ermittelt die Knotenkennung, lädt die Einstellungen und richtet Sensorpins und UART ein. `loop()` liest Buszeichen, lässt die Messung schrittweise weiterlaufen und sendet fällige Antworten. [BusStandby.h](BusStandby.h) übernimmt den Tiefschlaf und das Aufwecken.

### Die beiden Parserstufen

Beide Stufen liegen in [OdNode.h](OdNode.h). Am Beispiel `9U3,16` lässt sich verfolgen, welcher Teil der Software welche Zeichen auswertet.

1. **Protokollparser.** `receiveByte()` übergibt jedes gültige UART-Zeichen an `OdNode::accept()`. Ab `$` prüft die Funktion das Ziel (Kurzadresse, MAC oder `?`), die Zeichen und die Rahmenlänge. Bei CR prüft `evaluate()` den optionalen Tag. Übrig bleiben der Befehl `U3,16`, die Anzahl der geprüften Bytes und die Information, ob es ein Broadcast war.
2. **Kommandoparser.** `dispatch()` wählt anhand des Befehlsbuchstabens die Funktion. Bei `U` prüft es die Mindestprüflänge aus U2 und übergibt `3,16` an `user()`. Diese Funktion trennt am ersten Komma, liest den Index 3 und übergibt den Text `16` an `settings.write()`. Ohne Komma liest `9U3` den gespeicherten Wert. Für `M`, `R`, `S` und `D` prüft `dispatch()` die Mindestlänge aus U1 und ruft `measure()` auf. Die Befehle `I`, `T` und der Suchpuls `A` werden direkt in `dispatch()` behandelt.

Für die Antwort ergänzt `respond()` die aktuelle Kurzadresse, gegebenenfalls den Tag und das abschließende CR. Die Rückgabe `Reply`, `Silent` oder `Pulse` teilt der Hauptschleife mit, ob sie Text senden, still bleiben oder einen Suchpuls erzeugen soll. So bleibt das Bustiming an einer Stelle.

Bei `9M` startet `measure()` über `Measurements::start()` den Messauftrag. [Measurements.h](Measurements.h) liest dabei U3 und U4 und ermittelt die Feldzahl für `W`. Wiederholte Aufrufe von `poll()` führen die einzelnen Schritte aus. Erst `publish()` ersetzt den bisherigen Datensatz. Dort legst du fest, wie Zahlen, leere Felder und Fehler erscheinen. `9D` liest diesen Puffer ohne neue Wandlung.

### Einen U-Parameter ergänzen

**Ohne Codeänderung ausprobieren.** Auf diesem Knoten sind U5 bis U19 für eigene Texte frei. Mit `od_term.exe 8 12` und Kurzadresse 9 kannst du etwa einen Standort hinterlegen. Die Antworten sind ohne Tag und CR dargestellt.

| Eingabe | Antwort | Wirkung |
| --- | --- | --- |
| `9U5,Keller` | `>9U5,Keller` | Standort speichern |
| `9U5` | `>9U5,Keller` | Standort lesen |
| `9U5,` | `>9U5,` | Standort löschen |

Im eigenen Code liest du den Text mit `settings.read(5)`. Ein freier Parameter fasst bis zu 32 druckbare ASCII-Zeichen. `$`, `>` und `@` sind reserviert. Weitere Kommas gehören zum Wert. Übernimm einen solchen Text daher nur nach Prüfung in ein einzelnes Messfeld.

**Einen Zahlenwert einschränken.** Soll beispielsweise U6 nur einen leeren Wert oder eine Zahl von 0 bis 100 akzeptieren, ergänze in `Settings::valid()` direkt nach der Prüfung für U4 diese Zeile.

```cpp
if (index == 6) return !*value || decimal(value, 100) >= 0;
```

Damit akzeptiert der Knoten `9U6,75` und lehnt `9U6,101` mit `E,12` ab. Der letzte gültige Wert bleibt erhalten. `decimal()` aus [Settings.h](Settings.h) liefert bei leerem oder ungültigem Text `-1`. So kannst du beim Auslesen einen Ersatzwert wählen. Die gewünschte Wirkung des Parameters programmierst du dort, wo du ihn verwendest, etwa in `Measurements::start()` für eine Einstellung pro Messauftrag.

### Ein eigenes X-Kommando hinzufügen

Der 1-Wire-Sketch hat bisher keinen `X`-Handler. Das folgende **optionale Beispiel** ergänzt die Abfrage `XMASK` für beide Masken. Ergänze in `OdNode::evaluate()` die Liste `"IUMRDT"` um `X`, damit der Knoten auch bei `?X` Fehler meldet. Füge den Block in `OdNode::dispatch()` unmittelbar vor dem Zweig `if (*cmd == 'U')` ein.

```cpp
if (*cmd == 'X') {
    if (strcmp(cmd, "XMASK")) return error(1, bytes);
    if (bytes < size_t(atoi(settings.read(2)))) return error(11, bytes);
    return respond(bytes, "XMASK,%s,%s", settings.read(3), settings.read(4));
}
```

Nach dem Bauen und Hochladen liefert `9XMASK` bei U3 = 16 und U4 = 0 die Antwort `>9XMASK,16,0` zuzüglich Tag und CR. Wie beim Lesen mit `U` verlangt das Beispiel die in U2 festgelegte Prüflänge. Ein zu kurzer Tag ergibt `E,11`. `?XMASK` liefert dieselbe Antwort. Für mehrere eigene Funktionen zeigt der [Testknoten mit UserX.h](../xiao_samd21_test/UserX.h), wie du die Auswertung hinter `X` in eine eigene Datei auslagern kannst. Dazu gehört auch der aufrufende `X`-Zweig in dessen [OdNode.h](../xiao_samd21_test/OdNode.h).

### Tipps für Änderungen und Fehlersuche

- **Messung zuerst abschließen lassen.** Schon eine passende, korrekt gerahmte Anfrage mit gültigem optionalem Tag beendet den laufenden Auftrag, bevor `dispatch()` die Mindestprüflänge und die Parameter prüft. Auch `9U3` zwischen `9S` und dem Messende bricht die Wandlung auf Protokollebene ab.
- **Empfang freihalten.** Längere Arbeiten wie die Temperaturwandlung in kurze Schritte aufteilen. Im Kommandoparser keine Wartezeit mit `delay(800)` überbrücken. Sonst kann der Knoten währenddessen etwa `9T` verpassen.
- **Antworten über den Parser senden.** Nutze `respond()` und `error()`. Direkte Ausgaben auf `Serial1` würden das ODB-Timing umgehen. D6 und D7 bleiben für den Bus reserviert.
- **Puffergrenzen prüfen.** Empfang und Antwort haben jeweils 224 Byte einschließlich internem Nullzeichen. Der Messwertpuffer hat 64 Byte. Bei acht Feldern passen sieben Zeichen pro Feld, sieben Kommas und das Nullzeichen hinein. Mehr Nachkommastellen oder längere Fehlertexte erfordern eine erneute Größenprüfung.
- **Flash schonen.** Schreibe Einstellungen bei Änderungen. Für laufende Messwerte und Zähler eignet sich RAM. `settings.write()` überspringt identische Werte.

Weitere Einzelheiten stehen im [Protokollvertrag](../../../docus/protocol_contract.md), bei den [U-Parametern](../../../docus/opendomus_user_einstellungen_kommando_u.md) und in der [Anleitung für eigene X-Kommandos](../../../docus/opendomus_aktoren_kommando_x.md).

## Todo

### Tests am Aufbau

- [ ] **TMP1826 und TMP1827 prüfen.** Beide Typen im Zweidrahtbetrieb über SDQ testen. Während der Wandlung den HIGH-Pegel am Sensor messen. Anschließend alle acht Eingänge im Mischbetrieb mit Dallas prüfen.
- [ ] **CRC-Fehler am realen 1-Wire-Bus prüfen.** Für ROM-Adresse und Scratchpad jeweils eine fehlerhafte CRC einspeisen. Nur der betroffene Kanal soll `Err27` liefern. Bei der nächsten fehlerfreien Messung soll wieder die Temperatur erscheinen.

### Technische Optionen für spätere Erweiterungen

- [ ] **Mehrere Dallas-Sensoren an einem GPIO.** Mit `Search ROM` (`0xF0`) alle 64-Bit-IDs je Leitung ermitteln und ihre CRC-8 prüfen. Die Wandlung kann mit `Skip ROM` für alle Sensoren gemeinsam starten. Zum Auslesen jeden Sensor mit `Match ROM` (`0x55`) und seiner ID einzeln auswählen. Die Zuordnung von ID zu ODB-Messfeld dauerhaft festlegen, damit ein fehlender Sensor die übrigen Positionen nicht verschiebt. U3 und U4 beziehen sich bisher auf GPIOs.
- [ ] **Dallas im Zweidrahtbetrieb (Parasite Power).** Für eine spätere Platinenrevision einen schaltbaren starken Pull-up pro Leitung vorsehen. Strombedarf und Einschaltzeit auch bei mehreren gleichzeitig wandelnden Sensoren prüfen. Die aktuelle Platine versorgt Dallas über die dritte Ader. Für die TMP ist die Busversorgung bereits vorgesehen.
- [ ] **DS18B20 auf mögliche Klone prüfen.** Auffälligkeiten bei der parasitären Versorgung, Messrauschen und Übertragungsfehlern mit bekannten Originalen vergleichen. Eine gültige CRC allein belegt keine Echtheit. Siehe die [Dallas-Chronik im Winterarchiv](https://github.com/joembedded/winterarchiv/blob/29cbf1b5d12ce462d94e1cd098764ad3f97fec35/dallas_chronik/dallas_chronik.md#the-ugly--die-schattenarmee-der-doppelgänger), Abschnitt „The Ugly – Die Schattenarmee der Doppelgänger“ und Quelle 8.

### Referenz für nRF52

Im älteren Projekt liegen bereits auf nRF52-CPUs getestete Treiber. Die vier Dateien dienen als lokale Referenz für spätere Arbeiten und gehören nicht zum XIAO-Build.

```text
C:\nordic\projects\jo_SDI_und_Logger\sensor_libs\
    onewire.h
    onewire.c
    w2driver.h
    w2driver.c
```
