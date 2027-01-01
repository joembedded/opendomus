# OpenDomus ODB · XIAO SAMD21 · 8 × 1-Wire

Der Knoten misst bis zu acht Temperaturen und stellt sie über den OpenDomus-Bus (ODB) bereit. **Jeder Sensor hat einen eigenen GPIO und einen eigenen Pull-up.** Dallas- und TI-Sensoren können auf derselben Platine beliebig gemischt werden. Aktoren sind für diese Variante nicht vorgesehen.

Die [ODB-Basisplatine Rev. 1.4](../od_xiao_samd21/README.md) und der [Arduino-Testknoten](../../code/arduino/xiao_samd21_test/README.md) dienen als Vorlage. Der Sensorknoten übernimmt das Businterface und die ODB-Kommandos für Messung und Konfiguration.

**Sensorplatine Rev. 1.0 · Prototyp vom 01.01.2027.** Schaltplan, Layout und Fertigungsdaten liegen vor. Die [Achtkanal-Firmware](../../code/arduino/xiao_samd21_1wire/README.md) wurde mit einem DS18S20 an D10 getestet. Die vollständige Platinenprüfung steht noch aus.

[KiCad-Projekt](od_xiao_samd21.kicad_pro) · [Schaltplan als PDF](ansichten/Schaltplan.pdf) · [Oberseite](ansichten/top.png) · [Unterseite](ansichten/bottom.png) · [3D-Ansicht](ansichten/iso.png)

[![Oberseite mit OW1 bis OW4 am oberen Rand, OW5 bis OW8 am unteren Rand und J1 rechts](ansichten/top.png)](ansichten/top.png)

## Sensor anschließen

**Von der Kabelseite aus**, mit den Schrauben oben, ist die Reihenfolge bei allen acht Sensorklemmen von links nach rechts **GND · DQ · 3V3**. J1 ist der Busanschluss und hat eine andere Belegung.

Vor dem Verdrahten die Versorgung ausschalten. Pro Kanal gibt es eine dreipolige Klemme mit der Folge **1 GND · 2 DQ · 3 3V3**. Pin 1 ist am Dreieck und auf der Lötseite am eckigen Pad zu erkennen. Die Zahlen in den Tabellenzellen bezeichnen die Pins **am Sensor**. Bei fertigen Kabelfühlern gilt die Aderbelegung des Herstellers.

| Sensor | Klemme 1 · GND | Klemme 2 · DQ | Klemme 3 · 3V3 | Betriebsart |
| --- | --- | --- | --- | --- |
| DS18S20, TO-92 | Pin 1 GND | Pin 2 DQ | Pin 3 VDD | Drei Adern |
| DS18B20, TO-92 | Pin 1 GND | Pin 2 DQ | Pin 3 VDD | Drei Adern |
| TMP1826 / TMP1827 | Pin 4 GND und Pin 1 VDD | Pin 2 SDQ | frei | Zwei Adern, busgespeist |
| TMP1826 / TMP1827 | Pin 4 GND | Pin 2 SDQ | Pin 1 VDD | Drei Adern, optional |

**Dallas DS18S20 und DS18B20** erhalten immer eine eigene Versorgung über die dritte Ader. VDD mit 3V3 verbinden. Die Pinfolge oben gilt für TO-92. Bei anderen Gehäusen das jeweilige Datenblatt heranziehen.

**TI TMP1826 und TMP1827 im Zweidrahtbetrieb** beziehen ihre Energie über die Datenleitung SDQ. Direkt am Sensor Pin 1 (VDD) mit Pin 4 (GND) verbinden. Zum Knoten führen nur GND und SDQ. **Die 3V3-Klemme bleibt offen. Keine Brücke zwischen 3V3 und GND an der Klemme setzen.**

Bei beiden TI-Typen empfiehlt TI, ungenutzte Pins für ADDR (3), IO3 (5), IO0 (6), IO1 (7) und IO2/ALERT (8) am Sensor auf GND zu legen. Für die optionale Dreidrahtvariante die Verbindung von VDD nach GND entfernen und 100 nF zwischen VDD und GND direkt am Sensor vorsehen.

## Kanalbelegung und Anordnung

Das XIAO-Modul U1 hat auf einer Seite sechs frei nutzbare Pins D0 bis D5 und auf der anderen drei Pins D8 bis D10. D6 und D7 verbinden den Controller mit dem ODB-Interface. **D0/A0 bleibt frei**, zum Beispiel für eine spätere Status-LED mit Vorwiderstand.

Bei Blick auf die **Oberseite mit USB-C links und J1 rechts** laufen beide Reihen von links nach rechts. Die obere Reihe ist um 180° gedreht. Die Beschriftung gibt die tatsächliche Lage der Kontakte wieder.

| Rand | Klemmen von links nach rechts | Kontakte je Klemme von links nach rechts |
| --- | --- | --- |
| oben | J4 bis J7 · OW1 bis OW4 | 3V3 · DQ · GND |
| unten | J8 bis J11 · OW5 bis OW8 | GND · DQ · 3V3 |

| Eingang | Klemme | Pull-up | XIAO | U1-Pad |
| --- | --- | --- | --- | ---: |
| OW1 | J4 | R8 | D1 | 2 |
| OW2 | J5 | R9 | D2 | 3 |
| OW3 | J6 | R10 | D3 | 4 |
| OW4 | J7 | R11 | D4 | 5 |
| OW5 | J8 | R12 | D10 | 11 |
| OW6 | J9 | R13 | D9 | 10 |
| OW7 | J10 | R14 | D8 | 9 |
| OW8 | J11 | R15 | D5 | 6 |

OW8 führt von D5 um das TX/RX-Ende des Moduls zur unteren Reihe. OW1 bis OW7 verlaufen direkt auf der Unterseite.

| Weitere Anschlüsse | U1-Pad | Verwendung |
| --- | ---: | --- |
| D0/A0 | 1 | Reserve, ohne 1-Wire-Pull-up |
| D6/TX, D7/RX | 7, 8 | OpenDomus-Bus |
| 3V3_OUT, GND | 12, 13 | Versorgung der Sensorklemmen und Pull-ups |
| XIAO_5V | 14 | Gehört zur Versorgung des Moduls. Von den Sensoranschlüssen getrennt halten. |

GND und 3V3 werden gemeinsam verteilt. **OW1 bis OW8 sind acht getrennte Netze.** Kanalnummer und Signalfolge stehen auf beiden Platinenseiten. D4/D5 und D8 bis D10 stehen bei voller Belegung nicht gleichzeitig für I²C bzw. SPI zur Verfügung.

## Pull-ups bei 3,3 V

Pro Kanal einen **1,5-kΩ-Widerstand mit 1 % Toleranz** zwischen der jeweiligen Datenleitung und 3V3 auf der Platine bestücken, insgesamt acht Widerstände. Für einen Sensor je Leitung ist bei ausreichender Spannungsreserve kein zusätzlicher Pull-up-FET vorgesehen. Während der Temperaturwandlung kann der GPIO die Leitung freigeben. Der externe Widerstand hält sie auf HIGH.

Für den Zweidrahtbetrieb gibt TI in Abschnitt 8.3.3 beider Datenblätter die Dimensionierung vor. Bei 3,3 V beträgt der erforderliche HIGH-Pegel mindestens 0,8 × 3,3 V = 2,64 V. Für den Spannungsabfall am Pull-up bleiben damit 0,66 V.

| Sensor | Auslegungsstrom laut TI | Rechnerische Obergrenze | Pegel bei 1,5 kΩ und Auslegungsstrom |
| --- | ---: | ---: | ---: |
| TMP1826 | 300 µA | 2,20 kΩ | 2,85 V |
| TMP1827 | 400 µA | 1,65 kΩ | 2,70 V |

**2,2 kΩ** liegt beim TMP1826 bereits an der rechnerischen Grenze und ist beim TMP1827 zu groß. Im TMP1827-Datenblatt Rev. B verwendet das 5-V-Beispiel 300 µA. Für die Auslegung hier gilt der Wert von 400 µA aus der Kennwerttabelle 7.5. Die genannten Ströme dienen zur Dimensionierung des Pull-ups. Der typische Wandlungsstrom beträgt bei beiden TI-Typen 94 µA.

Bei LOW fließen über 1,5 kΩ höchstens rund 2,2 mA je Kanal. Bei HIGH im Ruhezustand fällt dieser Strom weg. Gegenüber 4,7 kΩ steigt der Strom bei LOW um rund 1,5 mA. Bei beispielsweise 4 ms LOW-Zeit pro Messung und einem Messintervall von einer Minute entspricht das im Mittel etwa 0,1 µA zusätzlich je Kanal.

Beim TMP1827 verbleiben rechnerisch nur 60 mV Reserve bei Nennwerten. Vor der Freigabe den Pegel am Sensor bei kleinster Versorgungsspannung, mit der längsten vorgesehenen Leitung und einschließlich der Bauteiltoleranzen prüfen. Zusätzliche Pull-ups auf fertigen Sensormodulen wirken parallel.

## Bus und Versorgung

J1 sitzt rechts. Die Drahtöffnungen zeigen nach außen. Von oben gesehen liegt **GND (3) oben, ODB (2) in der Mitte und VIN (1) unten**. VIN heißt im Schaltplan VSUP. Der Master stellt den Ruhepegel am Bus bereit. JP2 und R7 der Basisplatine entfallen ebenso wie die Steckbrettleisten J2 und J3.

- **Standardbestückung mit U2, JP1 offen.** Der MCP1703AT-5002E/CB erzeugt V5_REG. Über D3 gelangt diese Spannung abzüglich der Durchlassspannung an XIAO_5V. Für den Regler Spannungsreserve, Verlustleistung und wirksame Kapazität von C1 und C2 unter Last prüfen.
- **Nur USB** mit offenem VIN an J1.1. Die Versorgung hinter D3 an U1.14 prüfen. TP1 liegt vor D3.
- **JP1 nur dann schließen, wenn U2 fehlt und an J1.1 geregelte 5 V anliegen.** Die mitgelieferten Bestückungsdaten enthalten U2.
- TP1 (REG) führt V5_REG, TP2 TX, TP3 ODB, TP4 RX und TP5 GND. Die 3,3 V für Sensoren, Pull-ups und Buslogik liefert U1.12.

## Mechanik und Handmontage

Die Leiterplatte misst **47 × 56 mm**, ist 1,6 mm dick und hat auf beiden Kupferlagen GND-Flächen. Die vier unbeschichteten M2-Bohrungen haben 2,2 mm Durchmesser und ein Lochbild von **42 × 27,94 mm**. Ihre Mittelpunkte liegen von der linken oberen Ecke aus bei x = 2,5 und 44,5 mm sowie y = 14,06 und 42,00 mm. Unter der Platine Platz für XIAO, Lötstellen und USB-Stecker einplanen.

1. Nach der SMD-Bestückung JP1 auf offene Lötflächen kontrollieren. Vor dem Einlöten des Moduls über die Pads von J1 versorgen und TP1 sowie U1.14 gegen TP5 messen. Anschließend spannungsfrei machen.
2. U1 flach auf die Unterseite setzen. Die USB-C-Buchse zeigt von der Oberseite gesehen nach links. Alle 14 Randpads von Hand verlöten. Alle 14 Pads sind 4,25 × 2,00 mm groß. Sie stehen auf beiden Seiten rund 2,00 mm über die Modulkante hinaus, sodass die Lötstellen zugänglich und sichtbar bleiben. Die innen liegenden Pads 15–20 bleiben frei. Der Footprint von U1 hat keine Pastenöffnungen.
3. Neun identische [Phoenix Contact PT 1,5/ 3-3,5-H, Art. 1984620](https://www.phoenixcontact.com/en-us/products/printed-circuit-board-terminal-pt-15-3-35-h-1984620) von oben einsetzen und von unten löten. Alle Drahtöffnungen zeigen nach außen. Das Raster beträgt 3,50 mm, der Bohrdurchmesser 1,20 mm und der Mittenabstand benachbarter Sensorklemmen 11,60 mm.

In KiCad 10 die Datei `od_xiao_samd21.kicad_pro` **in diesem Ordner** öffnen. Der Dateiname entspricht der Basisplatine. Die mitgelieferten Bibliothekstabellen verweisen über `${KIPRJMOD}` auf das lokale XIAO-Symbol, den Footprint und das STEP-Modell in `lib`. Für die übrigen Modelle die KiCad-10-Standardbibliotheken installieren.

## JLCPCB-Fertigungsdaten

| Datei | Verwendung |
| --- | --- |
| [Gerber-ZIP](jlcpcb/od_xiao_samd21_1wire-Gerber.zip) | Zwei Kupferlagen, Lötstopp und Bestückungsdruck beidseitig, Paste oben, Außenkontur und getrennte Excellon-Dateien für PTH und NPTH |
| [BOM.csv](jlcpcb/BOM.csv) | 25 SMD-Teile in 13 Varianten mit LCSC- und Herstellerteilenummern |
| [CPL.csv](jlcpcb/CPL.csv) | Bestückungspositionen und KiCad-Drehwinkel in Grad, ausschließlich Oberseite |

Das ZIP für die Platine verwenden. Für die maschinelle Bestückung **Top** auswählen und BOM und CPL separat laden. U1 und die neun Klemmen separat beschaffen und von Hand löten. JP1, die Testpads und die Bohrungen sind Teil der Leiterplatte. [Bauteilauswahl und Orientierung](LCSC-Auswahl.md) vor einer Bestellung mit der JLCPCB-Vorschau vergleichen. Es wurde keine Bestellung ausgelöst.

Nach Änderungen den Schaltplan speichern, die Platine mit F8 aktualisieren, mit B neu füllen und speichern. In PowerShell im Projektverzeichnis `.\export_jlcpcb.ps1` ausführen. Das Skript kontrolliert ERC, DRC, Schaltplanabgleich, Kanalbelegung und Bestückung. Es erzeugt die drei Dateien in `jlcpcb`. Rohdaten und Prüfberichte stehen in `jlcpcb_entwurf`. Beide Verzeichnisse sind lokal von Git ausgenommen. Gerber, Bohrungen und CPL verwenden denselben absoluten KiCad-Ursprung in Millimetern. Die negativen Y-Werte in der CPL gehören zu diesem Ursprung.

**Prüfstand mit KiCad 10.0.4** · [ERC](jlcpcb_entwurf/ERC.rpt) und [DRC mit Schaltplanabgleich](jlcpcb_entwurf/DRC.rpt) ergaben keine Fehler, Warnungen, offenen Verbindungen oder Abweichungen. Der [Bohrbericht](jlcpcb_entwurf/drill.rpt) enthält 43 Durchkontaktierungen mit 0,30 mm, 27 Klemmenbohrungen mit 1,20 mm und vier M2-Bohrungen. Die 54 Pastenöffnungen wurden mit den Pads der 25 SMD-Teile verglichen.

## Firmware

Der [Arduino-Sketch XIAO-SAMD21-1Wire8Chan](../../code/arduino/xiao_samd21_1wire/README.md) startet die Wandlung auf allen passenden Kanälen gleichzeitig. Jede Leitung hat ihren eigenen Pull-up. Der [Treiber](../../code/arduino/xiao_samd21_1wire/ParallelWire.h) schaltet die acht Pins gemeinsam über PORTA. Er lässt sie während der Wandlung hochohmig. Die Firmware benötigt keine zusätzliche 1-Wire-Bibliothek.

Bei Kurzadresse `0` das OD-Terminal mit `od_term.exe 8 12` starten. `0M` liefert die Werte automatisch. Für eine stille Messung `0S` oder `?S` senden, eine Sekunde warten und mit `0D` auslesen. Das fünfte Feld gehört zu **OW5 an D10**. Deaktivierte Kanäle bleiben leer. Die Ausgabe endet am letzten aktivierten Kanal. [Fehlercodes](../../code/arduino/xiao_samd21_1wire/README.md#leere-felder-und-fehler) unterscheiden unter anderem eine LOW-Leitung (`Err22`) von einem fehlenden Präsenzimpuls (`Err23`).

| Parameter | Bit 0 bis Bit 7 in der Reihenfolge OW1 bis OW8 | Werkseinstellung |
| --- | --- | --- |
| `U3` | 1 aktiviert den Kanal. Mindestens einen Kanal auswählen. | `255` |
| `U4` | 1 für TMP1826/1827, 0 für DS18S20/DS18B20 | `0` |

Nur für den DS18S20 an D10 sind `0U3,16` und `0U4,0` passend. Auch mit der Werkseinstellung steht seine Temperatur im fünften Feld. [Kanalgewichte, Mischbetrieb und Prüfvorschrift](../../code/arduino/xiao_samd21_1wire/README.md#belegung-und-sensortyp-einstellen)

Bei Standardgeschwindigkeit und Busversorgung begrenzt TI den Betrieb beider TMP-Typen auf 125 °C bei einer Pull-up-Spannung über 2,5 V. Die Leitung und den Pegel unter Last am Sensor prüfen. Siehe die empfohlenen Betriebsbedingungen in Abschnitt 7 beider Datenblätter.

## Inbetriebnahme

- [x] Klemmenfolge, U1-Pads und acht getrennte Datenleitungen in Netzliste und Layout geprüft. ERC, DRC und Schaltplanabgleich bestanden.
- [ ] Am Prototyp Klemmen, Schraubenköpfe, Abstandshalter und USB-Stecker auf Freigängigkeit prüfen. Vor dem Einschalten auf Kurzschlüsse prüfen.
- [ ] Am Bus mit Master TX, ODB und RX an den Messpunkten vergleichen.
- [ ] Ohne Sensoren an jeder Klemme 3,3 V zwischen 3V3 und GND sowie HIGH an DQ prüfen.
- [x] Firmware am Testknoten mit DS18S20 an D10 geprüft. Bei `U3=16` lieferten `M` sowie `S` mit anschließendem `D` vier leere Felder und die Temperatur im fünften Feld.
- [ ] Am Platinenprototyp einen Dallas-Dreidrahtfühler und einen TI-Zweidrahtfühler prüfen.
- [ ] An der längsten Leitung den HIGH-Pegel während der TI-Wandlung und die Anstiegszeit bei Lesebits am Oszilloskop prüfen.
- [ ] Im Mischbetrieb alle acht Kanäle auslesen. Jeweils einen Fühler erwärmen und die Zuordnung prüfen. Bei einem fehlenden Fühler müssen die übrigen sieben Messwerte an ihrer Position bleiben.

## Projekt und Datenblätter

- [OpenDomus](../../Readme.md) · [Hardware der Basisplatine](../od_xiao_samd21/) · [Arduino-Testknoten](../../code/arduino/xiao_samd21_test/) · [Eigene Sensoren einbinden](../../docus/opendomus_arduino_sensoren_aktoren.md) · [Messkommandos](../../docus/opendomus_mess_kommandos_mrsd.md)
- [Seeed XIAO SAMD21](https://wiki.seeedstudio.com/Seeeduino-XIAO/) · [XIAO-Schaltplan](https://files.seeedstudio.com/wiki/Seeeduino-XIAO/res/Seeeduino-XIAO-v1.0-SCH-191112.pdf)
- [DS18S20](https://www.analog.com/media/en/technical-documentation/data-sheets/ds18s20.pdf) · [DS18B20](https://www.analog.com/media/en/technical-documentation/data-sheets/ds18b20.pdf)
- [TMP1826](https://www.ti.com/lit/ds/symlink/tmp1826.pdf) · [TMP1827](https://www.ti.com/lit/ds/symlink/tmp1827.pdf)
