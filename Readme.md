# OpenDomus

**Einige wenige bis ganz viele Sensoren, ein gemeinsamer Bus, drei Adern.** Dafür entwickeln wir OpenDomus, ein offenes Busprotokoll für Sensoren und Aktoren in Haus und Garten.

Stell dir vor, du möchtest in jedem Raum, an den Heizungsrohren und im Gewächshaus die Temperatur messen. Mit OpenDomus verlegst du eine gemeinsame Leitung und zweigst dort ab, wo du einen Sensor brauchst. So sparst du dir Dutzende einzelne Kabelwege zur Zentrale. Über denselben Bus kannst du auch ganze Reihen von Bewässerungsventilen schalten.

**OpenDomus ist ein rein privates Projekt und komplett Open Source.** V0.3 ist die erste offizielle Version. Jeder darf OpenDomus unter der [MIT-Lizenz](ausgangsbasis/opendomus-od-bus/LICENSE) frei verwenden, verändern und weitergeben, auch für kommerzielle Projekte.

**Vom ersten Test bis zum eigenen Gerät** findest du hier das [Busprotokoll](docus/protocol_contract.md), ein [Windows-Terminal](code/terminal/od_term_de.md) mit C-Quellcode, KiCad-Platinen zum Nachbauen und die passenden Arduino-Sketches mit Tests. Der PC übernimmt dabei die Rolle des Busmasters.

[Temperaturknoten nachbauen](#acht-temperaturfühler-an-einem-knoten) · [Erster Test am PC](#erster-test-am-pc) · [Eigene Sensoren und Aktoren](docus/opendomus_arduino_sensoren_aktoren.md) · [Schaltpläne](#schaltpläne-und-platine) · [Protokoll V0.3](docus/protocol_contract.md) · [MIT-Lizenz](ausgangsbasis/opendomus-od-bus/LICENSE)

![Beispiel für einen OD-Bus mit PC und Busadapter, Raumtemperatur, Kellerfeuchte, Bodenfeuchte, Ventil und Füllstandsmessung in der Zisterne](docus/img/od-bus-haus-garten.svg)

*Ein Master am PC, fünf Knoten und ein gemeinsamer OD-Bus (gelb). Die Zahlen sind die Knotenadressen.*

## Acht Temperaturfühler an einem Knoten

Am Heizkreisverteiler kannst du mit einer Platine Vorlauf und Rücklauf von vier Heizkreisen messen. Die acht Fühler schließt du direkt vor Ort an. Zur Zentrale führt nur die gemeinsame Busleitung. Das hält die Kosten pro Messstelle niedrig, denn alle acht Fühler teilen sich einen XIAO SAMD21, eine Stromversorgung und einen Busanschluss.

[![KiCad-Ansicht des Temperaturknotens mit je vier 1-Wire-Sensorklemmen oben und unten und dem OD-Bus-Anschluss rechts](kicad/od_xiao_samd21_1wire/ansichten/teaser.png)](kicad/od_xiao_samd21_1wire/README.md)

*Die acht Sensorklemmen haben jeweils eine eigene Datenleitung. Der XIAO sitzt auf der Unterseite der Platine.*

[Platine und Anschlussplan](kicad/od_xiao_samd21_1wire/README.md) · [Schaltplan als PDF](kicad/od_xiao_samd21_1wire/ansichten/Schaltplan.pdf) · [Arduino-Sketch und Inbetriebnahme](code/arduino/xiao_samd21_1wire/README.md) · [Bustest](code/arduino/xiao_samd21_1wire/test_1wire.py)

**Zum Einstieg reicht ein Fühler.** Schließe einen DS18S20 oder DS18B20 an OW1 an und lade den 1-Wire-Sketch auf den XIAO. Starte das [Terminal](code/terminal/od_term_de.md) mit zwölf Prüfbytes. Bei Werksadresse `0` aktiviert `0U3,1` nur diesen Eingang. `0M` startet die Messung und liefert die Temperatur in °C. Später kannst du über [U3 und U4](code/arduino/xiao_samd21_1wire/README.md#belegung-und-sensortyp-einstellen) weitere Eingänge aktivieren und die Sensortypen wählen, ohne den Sketch neu zu laden.

**Zehn Knoten mit je acht Fühlern ergeben 80 Messstellen an einem OD-Bus.** Gib den Knoten zum Beispiel die Adressen 1 bis 10. Sende im Terminal einmal `?S`, warte eine Sekunde und hole die Ergebnisse mit `1D`, `2D` bis `10D` ab. Alle Knoten messen parallel. Die Wartezeit für die Temperaturwandlung fällt nur einmal an. Dazu kommt die Übertragungszeit der zehn Antworten.

**So entsteht aus dem Testknoten ein eigenes Gerät.** Für den Temperaturknoten haben wir die Stromversorgung und die Busschnittstelle der [Basisplatine](kicad/od_xiao_samd21/README.md) übernommen und die acht Sensoranschlüsse ergänzt. Aus dem [Testsketch](code/arduino/xiao_samd21_test/README.md) stammen der Protokollparser, die Einstellungen und die Schlafsteuerung. Die Demo für Servos und die Zufallswerte entfallen. Der [Messablauf](code/arduino/xiao_samd21_1wire/Measurements.h) und die [Temperaturauswertung](code/arduino/xiao_samd21_1wire/Temperature.h) liegen in eigenen Dateien. So kannst du die Sensorfunktion ändern und testen, ohne den Busparser anzufassen.

**Stand der Erprobung.** Am Testknoten funktionieren die Messung mit einem DS18S20 und die Erkennung von Kurzschluss und fehlendem Sensor. Die [Softwaretests](code/tests/onewire_temperature.cpp) decken DS18S20, DS18B20, TMP1826 und TMP1827 ab. Die Praxistests mit TMP-Fühlern, allen acht Eingängen und dem Beispielaufbau mit 80 Messstellen stehen noch aus.

## Wie lassen sich 100 Sensoren verdrahten?

Der OD-Bus braucht eine **Datenader und eine gemeinsame Masse**. Im gezeigten Aufbau versorgt eine dritte Ader die Knoten. Bei lokaler Versorgung entfällt sie. Du kannst das Kabel als **Linie** von Sensor zu Sensor führen, im **Stern** auf mehrere Räume verteilen oder als **Baum** über mehrere Etagen verzweigen. Alle drei Formen lassen sich kombinieren.

![Beispiel für einen verzweigten OD-Bus mit einem Master und fünf Ästen zu je 20 Temperatursensoren mit den Adressen 1 bis 100](docus/img/od-bus-100-sensoren.svg)

*Fünf Äste mit je 20 Sensoren. Die grünen Punkte sind die Knoten, rechts stehen ihre Kurzadressen. Die gelben Linien zeigen den Verlauf des dreiadrigen Kabels.*

**Wie weit reicht der Bus?** Wir streben einen Radius von etwa **50–100 m** vom Master bis zum entferntesten Knoten an. Für V0.3 nennt die [Hardware-Spezifikation](docus/opendomus_hardware_spezifikation_physical_layer.md) als Richtwert **50–100 m Gesamtlänge**. Bei 10 m Hauptleitung und fünf Ästen zu je 12 m kommen zum Beispiel 70 m Kabel zusammen. Ob 100 Knoten bei vollem Radius zuverlässig arbeiten, hängt natürlich auch von Kabel, Bustreiber, optional stärkerem Überspannungsschutz und Versorgung ab und muss noch praktisch erprobt werden.

**Wie schaltest du viele Ventile auf einmal?** Du kannst in deinem Arduino-Sketch zum Beispiel `?XClose` als gemeinsamen Schließbefehl festlegen. Alle dafür programmierten Ventilknoten reagieren auf dieselbe Nachricht. Ihre Antworten können kollidieren. Prüfe den Zustand bei Bedarf anschließend für jedes Ventil einzeln. Über die jeweilige Adresse kannst du jedes Ventil auch einzeln steuern. Plane die Stromversorgung der Antriebe für das gleichzeitige Schalten ein. Die [Demo](docus/opendomus_aktoren_kommando_x.md) akzeptiert Broadcasts für `XServo1` und `XLED`. Kanal 3 bleibt einzeln adressiert.

## Passt OpenDomus zu deinem Projekt?

Wir, die Entwickler des OpenDomus-Busses, haben ihn für das eigene Zuhause entwickelt. Wir wollten einen Sensor im Keller genauso einfach abfragen wie einen im Garten, ohne an jeder Messstelle Funk einzurichten. Von [SDI-12](https://www.sdi-12.org/) haben wir die Idee übernommen, viele Geräte über eine Leitung mit menschenlesbaren Kommandos anzusprechen. OpenDomus hat ein eigenes Protokoll und eine eigene elektrische Schnittstelle. Auch von SDI-12 stammt die Idee, dass Sensoren ihren Energiehaushalt selbst steuern dürfen: Wenn nötig, kann ein Knoten jederzeit schlafen gehen und braucht damit nur minimal Strom, kann aber im Hintergrund – very smart – trotzdem Aufgaben ausführen, z. B. zählen oder Statistiken abgleichen. So etwas nennt sich [Edge-Computing](https://de.wikipedia.org/wiki/Edge_Computing).

**Der OD-Bus passt zu dir, wenn du Kabel verlegen kannst und deine Geräte selbst programmieren möchtest.** Du legst im Sketch fest, was deine Sensoren messen und welche Befehle deine Aktoren verstehen. Das Protokoll ist frei verfügbar. Für eigene OpenDomus-Knoten brauchst du keine Zertifizierung durch das Projekt.

| Einsatzort | Beispiele |
| --- | --- |
| Heizung | Vorlauf, Rücklauf und Raumtemperatur messen oder einen Servo am Ventil ansteuern |
| Keller und Dachboden | Temperatur und Luftfeuchte messen, einen Feuchtekontakt oder Schwimmerschalter abfragen |
| Garten | Bodenfeuchte messen, Ventile stellen und über ein Relais eine Pumpe schalten |
| Zisterne | Mit einem Distanzsensor den Füllstand bestimmen |

Mit V0.3 kannst du direkt am Windows-PC loslegen. Für später planen wir ein einziges Gateway, das den gesamten Bus über LoRa, Mobilfunk oder WLAN (Wi-Fi) anbindet.

## So arbeiten die Knoten zusammen

Der Master kann mit einem kurzen Kommando alle 100 Sensoren gleichzeitig messen lassen. Die Ergebnisse fragt er anschließend einzeln ab. Hier siehst du den Ablauf für zwei Knoten.

![Der Master startet beide Messungen mit ?S. Nach der Messzeit liest er mit 1D0 die Temperatur von Knoten 1 und mit 2D0 die Luftfeuchte von Knoten 2.](docus/img/od-bus-messablauf.svg)

Mit `?S` starten beide Sensoren gleichzeitig und bleiben still. Braucht jeder 900 ms, wartet der Master nur einmal die vollen 900 ms ab Ende der Anfrage. Danach liest er mit `1D0` die Temperatur (21,4 °C) und mit `2D0` die relative Luftfeuchte (47,2 %) aus. Hinzu kommt die Zeit für die Übertragung. Die Grafik zeigt die Terminaleingaben und die Antworten ohne Prüffeld.

**Eine zu frühe Abfrage bricht die laufende Messung des angesprochenen Knotens ab.** Er liefert dann den letzten fertigen Datensatz oder `E,20`, falls seit dem Neustart noch keiner vorliegt.

**Wie erkennt der Knoten Übertragungsfehler?** Der Bus arbeitet mit 9.600 Baud und 8N1. Das Terminal ergänzt die gewählte BLAKE2s-Prüfsumme und sendet bei Bedarf eine Weckfolge. Der Knoten prüft jede mitgesendete Prüfsumme. Ist sie falsch, führt er den Befehl nicht aus.

Der XIAO verlangt ab Werk mindestens drei Prüfbytes für Messbefehle und Messwertabrufe (`M`, `R`, `S`, `D`) und zwölf für Einstellungen (`U`). Bei [individuellen Befehlen mit `X`](docus/protocol_contract.md#8-anwendungsbefehle-x) entscheidet die Anwendung für jede Funktion selbst. In der Demo funktioniert `XLED` ohne Prüfsumme, `XServo1` braucht ab Werk mindestens drei Prüfbytes und Kanal 3 (`X3`) mindestens zwölf.

Die Prüfsumme hilft gegen Übertragungsfehler. Sie authentifiziert den Absender nicht und verhindert keine Wiederholungen aufgezeichneter Befehle. Betreibe den Bus in einer vertrauenswürdigen Umgebung.

## Erster Test am PC

[![OpenDomus-Platinen und ein bestückter XIAO SAMD21 auf dem Steckbrett neben zwei Servos](docus/img/xamd21_test.jpg)](docus/img/xamd21_test.jpg)

*Vom unbestückten Board zum Testknoten. Den ersten Versuch kannst du ohne angeschlossene Sensoren oder Servos machen.*

**Das [Windows-Terminal](code/terminal/od_term_de.md) übernimmt die komplette Rolle des Busmasters.** Du kannst alle Kommandos des Testknotens am PC ausprobieren, Adressen vergeben, Einstellungen ändern, Messreihen starten und eigene Aktorbefehle senden. Das Terminal zeigt dir bei manuellen Eingaben das Echo deiner Anfrage und alle eingehenden Textantworten. Bei stillen Befehlen wie `?S` siehst du nur das Echo. Fehlerhafte Prüfsummen markiert es direkt in der Ausgabe.

Verbinde den XIAO SAMD21 auf der [OD-Bus-Platine](kicad/od_xiao_samd21/README.md) über einen OD-Bus-Adapter mit dem PC. Der Adapter braucht eine [passende Treiberstufe](docus/opendomus_hardware_spezifikation_physical_layer.md) und muss das eigene Sendesignal zurücklesen. Lade den [Testsketch](code/arduino/xiao_samd21_test/README.md#bauen-und-hochladen) über den separaten USB-Anschluss des XIAO hoch.

**1. Terminal starten.** Öffne PowerShell im Projektverzeichnis. Die `8` steht für den Busadapter an COM8, die `12` für zwölf Prüfbytes. Passe die Portnummer an deinen PC an.

```powershell
.\code\terminal\od_term.exe 8 12
```

**2. Knoten finden.** Drücke **Tab** für den Bus-Scan. **F2** zeigt die gefundenen Gerätekennungen. Verwende für die ersten Schritte einen einzelnen Knoten mit der Werksadresse `0`. Bei mehreren neuen Knoten kannst du über die [Gerätekennung eine eigene Kurzadresse vergeben](docus/opendomus_user_einstellungen_kommando_u.md#4-beispiele-für-das-windows-terminal).

**3. Messen und schalten.** Gib die Befehle links einzeln am Prompt `od>` ein und bestätige mit Enter. Warte bei `0M` auf die acht Messwerte, bevor du `0D0` eingibst. Die Beispiele zeigen die Antworten ohne Prüffeld.

| Eingabe | Was der Testknoten macht |
| --- | --- |
| `0I` | Meldet sich mit `>0I0,XIAO-SAMD21-ODB,V0.3`. Die Versionsnummer hier gehört zur Firmware. |
| `0M` | Kündigt mit `>0W,8,900` acht Werte an und liefert nach etwa 900 ms automatisch acht Zufallswerte. |
| `0D0` | Gibt dieselben acht Werte noch einmal aus. |
| `0R9,99` | Startet eine Serie mit insgesamt 100 Messungen. Zum Abbrechen am leeren Prompt `$` **ohne Enter** drücken. Das Terminal sendet `0T`, der Knoten bestätigt mit `>0T`. |
| `0XServo1=63` | Simuliert Servo 1. Erfordert ab Werk mindestens drei Prüfbytes. |
| `0X,3,63` | Setzt den simulierten Servo auf Kanal 3 auf 63 Prozent und bestätigt mit `>0X,3,63`. |
| `0X3` | Liest den gespeicherten Sollwert zurück. |

**4. USB-Protokoll ansehen.** Öffne den seriellen Monitor am XIAO (hier COM5, 115.200 Baud, DTR aktiv). Sende nach dem Reset einmal `v`. Wiederhole `0X,3,63` auf COM8 und beobachte COM5.

```text
[7866 ms] WAKE D7 (simulated)
[7906 ms] RX $0X,3,63@XHOp5MKEZ96vgCB3
[7907 ms] Servo 3 (simulated) set to 63%
[7970 ms] SLEEP (simulated)
```

Für eine stabile USB-Verbindung simuliert der Sketch den Schlaf. Der Servo-Sollwert liegt im RAM. Es läuft kein PWM-Treiber. Mit `h` erhältst du die USB-Hilfe.

## Vom Testwert zum eigenen Sensor

Der **Seeed Studio XIAO SAMD21** ist klein, preiswert und mit Arduino einfach zu programmieren. Der stromsparende 32-Bit-Controller eignet sich für Knoten, die nur gelegentlich messen. Im [Dauerbetrieb](code/arduino/xiao_samd21_test/README.md#automatischer-tiefschlaf) schläft er zwischen den Anfragen und wacht über die Datenleitung wieder auf.

| [![Oberseite der Platine mit Bustreiber und dreipoliger Klemme](kicad/od_xiao_samd21/ansichten/top.png)](kicad/od_xiao_samd21/ansichten/top.png) | [![Unterseite der Platine mit XIAO SAMD21 und USB-C-Buchse](kicad/od_xiao_samd21/ansichten/bottom.png)](kicad/od_xiao_samd21/ansichten/bottom.png) |
| :---: | :---: |
| **Oberseite** · Bustreiber und Anschluss | **Unterseite** · XIAO SAMD21 |

Für eigene Anwendungen kannst du die Buslogik unverändert übernehmen.

- **Messen.** In [UserSensors.h](code/arduino/xiao_samd21_test/UserSensors.h) legst du fest, welche Werte ein Programm liefert und wie lange es braucht. Beispiele für einen Dallas DS18B20 über OneWire, einen Analogeingang, einen Schalter und einen Impulszähler sind enthalten.
- **Schalten.** In [UserX.h](code/arduino/xiao_samd21_test/UserX.h) bestimmst du die Bedeutung deiner `X`-Befehle. Als ersten echten Ausgang kannst du die eingebaute LED verwenden. Für Relais, Ventile und Servos brauchst du eine zum Aktor passende Ansteuerung und Versorgung.

[![KiCad-Ansicht des XIAO-Knotens mit Stiftleisten für das Steckbrett](kicad/od_xiao_samd21/ansichten/Steckbrett.png)](kicad/od_xiao_samd21/ansichten/Steckbrett.png)

**Der XIAO SAMD21 mit Arduino ist die bewusst einfach gehaltene Referenzimplementierung für ODB-Knoten.** Das [Protokoll](docus/protocol_contract.md) ist plattformunabhängig. Für weitere Knoten ist beispielsweise der nRF54L15 mit Zephyr vorgesehen. Bei einer Portierung passt du vor allem UART, Gerätekennung, nichtflüchtigen Speicher und Schlafsteuerung an die jeweilige Plattform an.

[Schritt für Schritt zum eigenen Sensor oder Aktor](docus/opendomus_arduino_sensoren_aktoren.md)

## Schaltpläne und Platine

| [![Schaltplan des OD-Bus-Knotens mit XIAO SAMD21, Revision 1.4](docus/img/xiao_samd21_schaltplan_rev1_4.jpg)](kicad/od_xiao_samd21/ansichten/Schaltplan.pdf) | [![Entwurf für einen OD-Bus-Master mit nRF54L15 und schaltbarer Busversorgung](kicad/sonstige/flexiblepower_odb_master.jpeg)](kicad/sonstige/flexiblepower_odb_master.jpeg) |
| :---: | :---: |
| [**XIAO-Knoten Rev. 1.4 · PDF**](kicad/od_xiao_samd21/ansichten/Schaltplan.pdf) | [**Master mit nRF54L15 · Entwurf**](kicad/sonstige/flexiblepower_odb_master.jpeg) |

**PC-UART statt nRF54L15.** Für den [Test am PC](#erster-test-am-pc) kannst du im rechten Schaltplan den nRF54L15 durch eine PC-UART ersetzen, zum Beispiel über einen USB-UART-Adapter. Die UART übernimmt das Senden und Empfangen an `MCU_TX` und `MCU_RX`. Die OD-Bus-Treiberstufe bleibt erhalten. Achte auf die im Entwurf vorgesehenen 2,5-V-Logikpegel, eine gemeinsame Masse und die separate Freigabe der Busversorgung über `MCU_EN`.

In den [KiCad-Projektdateien](kicad/od_xiao_samd21/README.md) findest du Schaltplan, Platine und Hinweise zur Montage. Am gesamten Bus gibt es genau einen zentralen Pull-down. Beachte beim Aufbau die [Hinweise zu Versorgung und Steckbrücken](kicad/od_xiao_samd21/README.md#anschließen-und-testen).

## Werkzeuge und Dokumentation

**Der komplette PC-Master liegt als leicht nachvollziehbarer C-Quellcode bei.** In [od_term.c](code/terminal/od_term.c) kannst du vom Tastendruck bis zur Antwort verfolgen, wie der Master mit einem Knoten spricht. Dazu gehören die [Prüfsummenberechnung](code/blake2s.h), die [Version des Protokolls](code/opendomus_version.h) und die [Offline-Tests in C](code/terminal/test_od_term.c). Die [Bauanleitung](code/terminal/od_term_de.md#übersetzen-und-testen) zeigt, wie du das Terminal selbst übersetzt und testest.

| Aufgabe | Werkzeuge und Anleitungen |
| --- | --- |
| ODB implementieren | [Verbindlicher Protokollvertrag V0.3](docus/protocol_contract.md) |
| Kommandos senden | [Windows-Terminal und Bedienung](code/terminal/od_term_de.md) · [C-Quellcode](code/terminal/od_term.c) |
| Änderungen testen | [Terminaltests ohne Hardware](code/terminal/od_term_de.md#übersetzen-und-testen) · [Bustests mit Python und XIAO](code/arduino/xiao_samd21_test/README.md#ausprobieren) · [Testskript](code/arduino/xiao_samd21_test/test_bus.py) |
| Prüfsummen nachrechnen | [BLAKE2s-Testkonsole](code/tests/blake2s_c_console_docu.md) |
| Eigene Hardware entwickeln | [Elektrik](docus/opendomus_hardware_spezifikation_physical_layer.md) · [Frames, Timing und Fehler](docus/opendomus_protokollspezifikation_layer_2_framing_timing.md) |
| Geräte einrichten | [Bus-Scan](docus/opendomus_busscan_arbitrierung.md) · [Identifikation](docus/opendomus_identifikation_kommando_i.md) · [Einstellungen](docus/opendomus_user_einstellungen_kommando_u.md) |
| Kommandos nachschlagen | [Messen und Auslesen](docus/opendomus_mess_kommandos_mrsd.md) · [Aktoren steuern](docus/opendomus_aktoren_kommando_x.md) |

## Wie es weitergeht

Neben dem Gateway planen wir ein Kommando für höhere Baudraten wie 38.400 Baud und einen optionalen Binärblockmodus für schnelle, energiesparende Übertragungen. Diese Erweiterungen sind [für spätere Versionen vorgesehen](docus/der_opendomus_bus_einleitung_motivation.md#ausblick-auf-höhere-baudraten-und-binärblöcke).

**Mach mit.** Protokoll, Quellcode, Tests und Platinenentwurf sind offen. Wir freuen uns über neue Sensortreiber, Portierungen und Bilder deiner Projekte. Gerade bei langen Leitungen helfen anderen auch deine Erfahrungen mit Kabeltyp, Länge, Teilnehmerzahl und Baudrate.

[MIT-Lizenz](ausgangsbasis/opendomus-od-bus/LICENSE) · OpenDomus V0.3 · 01.01.2027
