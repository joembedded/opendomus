# OpenDomus (OD-Bus) – Hardware-Spezifikation (Physical Layer)

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Einführung](der_opendomus_bus_einleitung_motivation.md) · [Layer-2-Spezifikation](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [XIAO-Platine Rev. 1.4](../kicad/od_xiao_samd21/README.md)

**Das [ODB-Standardprofil V0.3](protocol_contract.md#1-leitung) verwendet 9.600 Baud bei 8N1.** Die Angaben zu den Bustreibern und erreichbaren Leitungslängen sind bewusst vorsichtig gewählt. Bei langen Leitungen kann die Busspannung nach dem Abschalten des Senders so langsam fallen, dass der Empfänger beim nächsten Bit noch keinen sicheren LOW-Pegel erkennt. Kabeltyp, Verzweigungen, Teilnehmerzahl und Pull-down beeinflussen diesen Verlauf.

Für die Auslegung sind die Pegelbänder in Abschnitt 3 und das gemeinsame Sendeverhalten in Abschnitt 4 maßgeblich. Die Schaltungen und Reichweiten sind Beispiele für konkrete Betriebsbedingungen. Abschnitt 6 beschreibt die Prüfung am eigenen Aufbau.

## 1. Übersicht & Bus-Parameter

Der OpenDomus-Bus (OD-Bus) ist ein **Eindraht-Halbduplex-Multidrop-Bus** nach dem **Wired-OR-Prinzip**, ausgelegt für kostengünstige, stromsparende Sensor- und Aktor-Netzwerke (Ultra-Low-Power).

| Parameter | Spezifikation |
| :--- | :--- |
| **Übertragungsart** | Asynchroner Standard-UART, Halbduplex (Eindraht + GND + optional $V_\text{SUP}$) |
| **Standardbaudrate** | **9.600 Baud, 8N1** ohne Flusssteuerung |
| **Höhere Baudraten** | **38.400 Baud** sind hier ein Rechenbeispiel für geringe Buskapazität. Ein [Kommando zur Umschaltung](der_opendomus_bus_einleitung_motivation.md#ausblick-auf-höhere-baudraten-und-binärblöcke) ist für eine spätere Version geplant. Die [Zeiten des Bus-Scans](opendomus_busscan_arbitrierung.md) gelten nur bei 9.600 Baud. |
| **Topologie** | **Linie, Stern, Baum** oder Mischformen |
| **Leitungslänge** | ca. **50–100 m** Gesamtlänge (abhängig von Kabel- und Knotenkapazität) |
| **Terminierung** | Kein Abschluss mit dem Wellenwiderstand der Leitung. Genau **ein zentraler Pull-Down-Widerstand ($R_\text{PD}$)** im Bus erforderlich |
| **Adressierung** | Kurzadressen `0` bis `255` (Werkseinstellung `0`), direkte MAC-Adresse mit `#` und Broadcast mit `?`. Die elektrische Belastung begrenzt die tatsächliche Knotenzahl. |
| **Mehrere Master** | Genau ein Master ist aktiv. Die Master koordinieren ihren Zugriff außerhalb von ODB. Es gibt genau einen zentralen Pull-down. |

---

## 2. Topologie-Übersicht

Da der Bus nicht hochfrequent terminiert werden muss, sind freie Mischtopologien (Linie + Stern) möglich. Die Leitung wird im Ruhezustand über genau einen zentralen Pull-Down-Widerstand ($R_\text{PD}$, typischerweise am Haupt-Master) auf $0\,\text{V}$ gehalten.

```text
                        +-----------------+
                        |   Master 1      |  (Haupt-Master)
                        |  [TX/RX + R_PD] |
                        +--------+--------+
                                 |
    =============================+=============================  ODB (Datenleitung)
    |              |             |             |              |
    | (Linie)      |             | (Stern)     |              | (Linie)
    |              |             +-------+     |              |
+---+----+     +---+----+        |       | +---+----+     +---+----+
| Knoten |     | Knoten |    +---+--+ +--+---+      |     | Master |
|  #1    |     |  #2    |    | Kn.3 | | Kn.4 |      |     |   2    |
| (hoch- |     | (hoch- |    |(hoch-| |(hoch-|      |     | (ohne  |
| ohmig) |     | ohmig) |    |ohmig)| |ohmig)|      |     |  R_PD) |
+--------+     +--------+    +------+ +------+      |     +--------+
                                                    |
                                                +---+----+
                                                | Knoten |
                                                | ..#255 |
                                                +--------+

    ===========================================================  GND (gemeinsame Masse)
```

---

## 3. Pegelbänder auf der Datenleitung

Maßgeblich ist die Spannung **am ODB-Anschluss des jeweiligen Empfängers gegen dessen lokale Masse zum Abtastzeitpunkt**. Für das Standardprofil gelten die folgenden Pegelbänder. Die elektrische Leitung ist gegenüber dem UART invertiert.

| Spannung an ODB | Elektrischer Buszustand | UART nach Invertierung | Verwendung |
| --- | --- | --- | --- |
| 0 V bis unter 1,0 V | **LOW (0)** | **1** (Mark) | Ruhe, Stoppbit, Datenbit 1 |
| 1,0 V bis unter 2,5 V | **Übergangsband** | keine eindeutige Zuordnung | Durchgang während einer Flanke |
| 2,5 V bis 5,0 V einschließlich | **HIGH (1)** | **0** (Space) | Startbit, Datenbit 0, Weck-, Such- oder Alarmpuls |

Ein Empfänger, der diese Bänder unterstützt, muss LOW und HIGH im jeweils **gesamten** angegebenen Band sicher erkennen. Ein Sender legt die stabilen Pegel mit Reserve in diese Bänder. Spannungen oberhalb von 5 V liegen außerhalb des üblichen Signalbereichs. Ob sie zulässig sind, hängt von der Auslegung aller angeschlossenen Geräte ab.

### Schaltschwelle und Flanken

**Etwa 1,7 V** sind ein guter Ausgangspunkt für die Empfängerschwelle. Die genaue Schwelle darf innerhalb des Übergangsbandes variieren. Bei einem Eingang mit Hysterese liegen dort zwei Schwellen, eine für die steigende und eine für die fallende Flanke. Im Übergangsband können zwei Empfänger deshalb zeitweise unterschiedliche Zustände melden.

Die Kabelkapazität beeinflusst, **wann** die Spannung eine Schwelle erreicht. Nach dem Abschalten des letzten Senders entlädt der Pull-down die Leitung. Je höher die Gesamtkapazität, desto länger dauert die Rückkehr zu LOW. Der Durchgang durch das Übergangsband ist normal. Zum Abtastzeitpunkt soll die Spannung bereits im vorgesehenen LOW- oder HIGH-Band liegen.

### Projektspezifische Anpassung

Ein Projekt kann die Bänder an Kabel, Last, Temperaturbereich und Baudrate anpassen. Dazu hält es den höchsten sicheren LOW-Pegel, den niedrigsten sicheren HIGH-Pegel und die zulässige obere Signalspannung fest. Alle Sender und Empfänger am selben Bus müssen diese Vereinbarung einhalten. Die Zuordnung zu den UART-Bits bleibt gleich.

Beispielsweise nennt die diskrete Referenzschaltung eine Schaltschwelle von 2,66 V bei −40 °C. Damit erkennt diese Variante 2,5 V bei Kälte nicht sicher. Für diesen Einsatz kommen eine angepasste Empfangsstufe oder ein höherer vereinbarter Mindestpegel für HIGH mit ausreichender Reserve infrage.

## 4. Versorgung und Treibervarianten

Die optionale Versorgungsader (`V_SUP`, je nach Schaltplan auch `VSUP`, `V_BUS` oder `V_BUS_OUT`) speist die Knoten. Mehr als 6,5 V sind nur zulässig, wenn alle angeschlossenen Versorgungsstufen dafür ausgelegt sind. Die Datenader `ODB` führt die Signale aus Abschnitt 3. Beide beziehen sich auf `GND`. Der zulässige Versorgungsbereich ergibt sich aus den eingesetzten Komponenten und den Anforderungen aller Knoten.

Für Wired-OR treibt ein aktiver Sender ODB in Richtung HIGH. Für eine elektrische 0 gibt er die Leitung frei. Der zentrale Pull-down stellt dann den Ruhepegel her, sobald kein anderer Sender mehr aktiv ist. So dürfen mehrere Knoten gleichzeitig einen Suchpuls erzeugen. Auch bei abgeschalteter Versorgung dürfen einzelne Knoten die Leitung nicht blockieren oder über sie ungewollt versorgt werden.

### Empfang im Schlaf

Auch wenn die CPU schläft, muss die erste Weckflanke an einer aktiven Weckquelle ankommen. Bei ODB steigt dazu die Datenleitung auf HIGH, der invertierte UART-Eingang geht auf LOW. Der Referenzknoten nutzt dafür D7. Eine abgeschaltete Busversorgung kann diese Funktion nur erhalten, wenn der Knoten und seine Empfangsstufe anderweitig versorgt bleiben.

Für die Energiebilanz zählen auch der Ruhestrom von Regler und Empfangsstufe sowie Aufwachvorgänge durch fremde Frames. Die [Weckfolge](opendomus_protokollspezifikation_layer_2_framing_timing.md#wecken) muss zum langsamsten angesprochenen Empfänger passen.

### Schaltungsbeispiele

Die folgenden Entwürfe zeigen mögliche Umsetzungen. Bauteile, Widerstandswerte und Versorgungsspannen sind Beispiele. Die älteren Referenzen in `ausgangsbasis` dienen nur der elektrischen Auslegung. In V0.3 erfolgt der Bus-Scan mit `A` und die stille Messung mit `S`. Für das Protokoll zählen das Verhalten an ODB und die zeitgerechte Erkennung der Bits.

| Variante | Funktionsweise | Worauf es ankommt |
| --- | --- | --- |
| Master mit Lastschalter und Operationsverstärker | Der nRF54L15 schaltet über `MCU_EN` die Versorgung der Knoten per eFuse. Der Operationsverstärker erzeugt aus `MCU_TX` das invertierte Sendesignal. Diode und 470 Ω koppeln es an ODB. | Der Entwurf sieht 4–16 V auf der Versorgungsader vor. Die Gegenkopplung bestimmt den angestrebten Ausgangspegel. Bei niedriger Versorgung und hoher Last den tatsächlich erreichbaren HIGH-Pegel prüfen. |
| [XIAO-Sensorknoten Rev. 1.4](../kicad/od_xiao_samd21/README.md#anschließen-und-testen) | Der UART steuert über BSS138 und BC857C eine diskrete Sendestufe. Bei externer Versorgung in Standardbestückung speist der lokale 5-V-Regler U2 die Stufe über D3. Der BC847C invertiert das Empfangssignal. | Bei 4 V Eingang liefert der Linearregler weniger als 5 V. Spannungsabfälle an Regler, Diode, Serienwiderstand und Kabel berücksichtigen. |
| Diskrete Sendestufe aus der Busversorgung | Der Mikrocontroller steuert die Transistorstufe direkt an. Der erreichbare HIGH-Pegel hängt von Versorgung und Buslast ab. | Bei höherer Versorgung kann eine zusätzliche Begrenzung erforderlich sein. Den Stromverbrauch während der HIGH-Phasen berücksichtigen. |

**Anschluss der XIAO-Platine.** Bei Standardbestückung mit U2 bleibt JP1 offen. JP1 darf nur bei unbestücktem U2 und geregelter externer 5-V-Versorgung geschlossen werden. JP2 schaltet R7 (2,2 kΩ) als zentralen Pull-down zu. Als Teilnehmer bleibt JP2 offen. Für Belegung und Messpunkte gilt die [Platinenanleitung](../kicad/od_xiao_samd21/README.md).

### Pegelbegrenzung und Schutz

Eine passend dimensionierte Zenerdiode kann zusammen mit einer Strombegrenzung den HIGH-Pegel begrenzen. Sobald sie leitet, entsteht zusätzliche Verlustleistung. Für die Auslegung zählen die tatsächliche Klemmspannung beim jeweiligen Strom, die Dauer der HIGH-Phasen und der Gesamtstrom bei gleichzeitig aktiven Sendern.

Eine ESD-Schutzdiode fängt kurze Störimpulse ab. Die Durchbruchspannung bei 1 mA ist ein Prüfwert. Sie sagt weder die Klemmspannung bei einem ESD-Impuls noch den genauen HIGH-Pegel im Betrieb voraus. Soll ODB höchstens 5 V erreichen, muss die Sendestufe oder eine separate Begrenzung diesen Wert einhalten.

### Bauteilhinweis für D2

`D2` bezeichnet hier die Schutzdiode im Schaltplan. Der digitale Anschluss D2 des XIAO ist davon unabhängig. Die [XIAO-Platine](../kicad/od_xiao_samd21/od_xiao_samd21.kicad_sch) sieht eine PESD5V0S1BA vor. Bei vielen Knoten oder knapper Zeitreserve für die fallende Flanke empfiehlt sich die **Toshiba DF2B7AFU** als Alternative. Beide Dioden sind bidirektional und verwenden das Gehäuse SOD-323.

| Datenblattwert bei 25 °C | [Nexperia PESD5V0S1BA, Tabelle 6](https://assets.nexperia.com/documents/data-sheet/PESD5V0S1BA.pdf) | [Toshiba DF2B7AFU, Abschnitt 8](https://toshiba.semicon-storage.com/info/docget.jsp?did=55588&prodName=DF2B7AFU) |
| --- | ---: | ---: |
| Maximale Sperr-Arbeitsspannung | 5,0 V | 5,5 V |
| Durchbruchspannung bei 1 mA | 5,5–9,5 V | 5,8–7,8 V |
| Kapazität bei 0 V und 1 MHz | typ. 35 pF, max. 45 pF | typ. 8,5 pF, max. 10 pF |

Bei 20 Schutzdioden ergeben sich aus den maximalen Kapazitäten am angegebenen Messpunkt **900 pF** für Nexperia und **200 pF** für Toshiba. Die Toshiba-Diode hält damit die Annahme von höchstens 20 pF pro Schutzdiode aus Abschnitt 5 ein. Bei der Nexperia-Diode die höhere Kapazität in der Simulation berücksichtigen.

Vor einem Wechsel die Lötflächen und die Schutzwirkung am konkreten Eingang prüfen. Für einen Preisvergleich bei gleicher Stückzahl siehe [DigiKey für Nexperia](https://www.digikey.de/de/products/detail/nexperia-usa-inc/PESD5V0S1BA-115/1157463) und [DigiKey für Toshiba](https://www.digikey.de/en/products/detail/toshiba-semiconductor-and-storage/DF2B7AFU-H3F/10259892).

## 5. Buslast und Pull-down

Die Empfangseingänge liegen parallel. Die diskrete Referenz sieht möglichst hochohmige Eingänge von etwa 200–250 kΩ vor. Mit steigender Knotenzahl sinkt der Gesamtwiderstand und damit auch der HIGH-Pegel. Die Kapazitäten von Kabeln, Eingängen und Schutzdioden addieren sich. Die Referenzrechnung setzt pro Schutzdiode höchstens 20 pF an. Für die XIAO-Platine mit PESD5V0S1BA gelten daher andere Lastannahmen.

### Zentralen Pull-down auswählen

Ein einziger Widerstand `R_PD` entlädt die Leitung, wenn alle Sender sie freigeben. Ein kleinerer Widerstand beschleunigt die fallende Flanke, belastet aber den aktiven Sender stärker.

Die Hardware-Referenz rechnet mit 6 V Treiberversorgung, etwa 100 pF/m Kabelkapazität und 470 Ω Sendewiderstand für eigene Knoten. Daraus ergeben sich die folgenden Richtwerte für die maximale Baudrate. Die Tabelle beschreibt die elektrische Auslegung der Referenzschaltung. Sie enthält weder gemessene Reichweiten der XIAO-Platine noch eine Liste der in V0.3 per Kommando wählbaren Baudraten.

| `R_PD` | 10 m | 50 m | 100 m |
| --- | ---: | ---: | ---: |
| 4,7 kΩ | 19.200–31.200 | 9.600 | 4.800 |
| 2,2 kΩ | 38.400 | 19.200 | 9.600 |

Für 50 m bei 9.600 Baud ist 4,7 kΩ der Ausgangswert. Bei 100 m und gleicher Baudrate nennt die Referenz 2,2 kΩ. Bei Fremdsensoren mit 2 kΩ Sendewiderstand betrachtet sie auch 10 kΩ als Pull-down. Allein der Widerstand gewährleistet keine [SDI-12-Kompatibilität](https://www.sdi-12.org/specification.php).

## 6. Simulation und Prüfung am Aufbau

Die HTML-Simulation und das LTspice-Modell sind nicht im Repository enthalten. Die HTML-Simulation zeigt, wie Buskapazität, Pull-down und Temperatur die Schaltschwelle und die Verzögerung zwischen TX und RX beeinflussen. Sie rechnet für die Kabellänge mit 70 pF/m. Für einen Vergleich mit Abschnitt 5 daher dieselbe **Gesamtkapazität** einstellen. Bei Sternen zählt die Summe der Zweiglängen.

Das LTspice-Modell enthält einen Temperaturdurchlauf bei −40 °C, 25 °C und 85 °C. Beide Modelle untersuchen diskrete Transistorstufen. Für den Operationsverstärker im Masterentwurf ist eine eigene Prüfung erforderlich.

1. **Ruhezustand prüfen.** Bei freigegebenen Sendern ODB gegen die lokale Masse messen. Die Leitung soll nahe 0 V liegen. Bei schaltbarer Versorgung auch das Ein- und Ausschalten prüfen.
2. **Pegel unter Last messen.** Master und Knoten abwechselnd senden lassen. Bei minimaler Versorgung und größter Last den niedrigsten HIGH-Pegel am ungünstigsten Empfänger prüfen. Bei maximaler Versorgung und geringer Last den höchsten Pegel prüfen, auch bei gemeinsamen Suchpulsen.
3. **Flanken prüfen.** Mit wechselnden Bits (z. B. `0x55`) TX, ODB und RX vergleichen. Bei 9.600 Baud dauert ein Bit rund 104 µs, bei 38.400 Baud rund 26 µs. Prüfen, ob ODB zum jeweiligen Abtastzeitpunkt im richtigen Band liegt. Besonders auf die fallende Flanke bei hoher Kabelkapazität und geringer Last achten.
4. **Aufwachen prüfen.** Den Knoten in den vorgesehenen Schlafzustand gehen lassen. Die Zeit von der ersten Weckflanke bis zur Empfangsbereitschaft messen. Prüfen, ob der Knoten das `$` und die vollständige Adresse nach der kürzesten vorgesehenen Weckfolge zuverlässig empfängt. Den Strom über einen ganzen Zyklus aus Schlafen, Messen, Rechnen und Übertragen erfassen.
5. **Betriebsbereich festhalten.** Versorgung, Temperatur, Kabeltyp, Gesamtlänge, Knotenzahl, Pull-down, Baudrate und gemessene Pegel dokumentieren. Abweichende Pegelbänder zusammen mit den dafür geprüften Knoten angeben.
