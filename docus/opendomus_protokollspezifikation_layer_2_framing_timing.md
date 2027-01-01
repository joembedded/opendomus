# OpenDomus (OD-Bus) – Layer 2: Framing, Timing und Integrität

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Verbindlicher Protokollvertrag](protocol_contract.md) · [Einführung](der_opendomus_bus_einleitung_motivation.md) · [Elektrische Schnittstelle](opendomus_hardware_spezifikation_physical_layer.md) · [Bus-Arbitrierung](opendomus_busscan_arbitrierung.md) · [Identifikation](opendomus_identifikation_kommando_i.md) · [User-Parameter](opendomus_user_einstellungen_kommando_u.md) · [Messkommandos](opendomus_mess_kommandos_mrsd.md) · [Aktoren X](opendomus_aktoren_kommando_x.md)

**Der Master beginnt jede Anfrage mit `$`. Ein Knoten beginnt jede gerahmte Antwort mit `>`.** Beides sind einzelne ASCII-Bytes. Ein Knoten sucht im empfangenen Bytestrom nur nach `$`. Er braucht fremde Antworten weder zu speichern noch deren Prüfsumme zu berechnen.

Dieses Dokument beschreibt das Verhalten auf dem Halbduplex-Bus in OpenDomus V0.3. Das Standardprofil verwendet **9.600 Baud bei 8N1**. Die Angaben für 38.400 Baud dienen als Rechenbeispiele. Ein Kommando zum Wechsel der Baudrate wird erst in einer späteren Version definiert. Auf dem Bus sendet jeweils nur ein Master. Bei mehreren Mastern muss deren Zugriff vorab koordiniert sein.

## 1. Aufbau eines Frames

```text
Anfrage   $<Zieladresse><Kommando>[<Parameter>][@<Tag>]<CR>
Antwort   ><Kurzadresse><Kommando>[<Nutzdaten>][@<Tag>]<CR>
```

Spitze Klammern bezeichnen Platzhalter. `<CR>` und `<LF>` stehen für einzelne Steuerbytes. Eckige Klammern kennzeichnen optionale Felder. Direkt auf die Ziel- oder Kurzadresse folgt ein ASCII-Großbuchstabe von `A` bis `Z`. Der Großbuchstabe wählt die Befehlsfamilie. Den gesamten weiteren Text bestimmt das jeweilige Kommando, etwa `M9` oder `XServo1=63`. Ein Wecksignal kann der Anfrage vorausgehen und gehört nicht zum Frame.

| Zeichen | Byte | Funktion |
| --- | --- | --- |
| `$` | `0x24` | Beginn einer Masteranfrage |
| `>` | `0x3E` | Beginn einer Knotenantwort (ein einzelnes Größerzeichen) |
| `#` | `0x23` | Beginn einer direkten MAC-Adresse |
| `?` | `0x3F` | Broadcast anstelle einer Zieladresse |
| `,` | `0x2C` | Feldtrenner gemäß Kommando |
| `@` | `0x40` | Leitet eine vorhandene Prüfsumme ein. Ohne Prüfsumme entfällt das Zeichen |
| `<CR>` | `0x0D` | Ende des Frames. Ein unmittelbar folgendes `<LF>` (`0x0A`) wird ignoriert. |

Parameter und Nutzdaten bestehen aus druckbaren ASCII-Zeichen. Die reservierten Zeichen `$`, `>`, `@`, CR und LF dürfen darin nicht vorkommen. Für Binärdaten oder Texte mit diesen Zeichen kann ein Kommando ein Base64-Feld vorsehen. Der Frame bleibt dabei als ASCII-Text lesbar. So bleibt ein neues Startzeichen auch nach einem verlorenen CR eindeutig erkennbar.

Für schnelle, energiesparende Übertragungen größerer Datenmengen ist ein [optionaler Binärblockmodus](der_opendomus_bus_einleitung_motivation.md#ausblick-auf-höhere-baudraten-und-binärblöcke) geplant. V0.3 definiert dafür noch kein Kommando und kein Blockformat.

### Identifikation mit und ohne Prüfsumme

Bei der Inbetriebnahme mit genau einem antwortenden Knoten sind beide Varianten zulässig. Die Leerzeile trennt die Beispiele.

```text
$?I<CR>
>3I0,Test-Sensor-ODB,V0.3<CR>

$?I@+Ey/<CR>
>3I0,Test-Sensor-ODB,V0.3@onLZ<CR>
```

Der Master bestimmt mit seiner Anfrage, ob die Antwort ein Prüffeld enthält. Im zweiten Beispiel berechnet jede Seite drei eigene BLAKE2s-Prüfbytes. Die vier Base64-Zeichen der Anfrage und der Antwort unterscheiden sich.

### Beispiel einer Messwertabfrage

```text
$1D0@YSIi<CR>
>1D0,21.4,42.1@Bzo1<CR>
```

Der Master liest den gemeinsamen Messwertpuffer von Knoten `1`. Im Beispiel ist die letzte Messung abgeschlossen und `U1=3`. Beide Frames verwenden drei Prüfbytes. Die Zeichenfolge `<CR>` steht jeweils für genau ein Byte. Es werden weder Anführungszeichen noch ein abschließendes Nullbyte übertragen.

## 2. Adressen und Antwortarten

| Adressart | Format | Beispiel |
| --- | --- | --- |
| Kurzadresse | Dezimal `0` bis `255` ohne führende Nullen | `$0I<CR>`, `$42I<CR>` |
| Broadcast | Ausschließlich `?`, nur in Anfragen | `$?I<CR>` |
| Direkte MAC-Adresse | `#` gefolgt von genau 16 Hexziffern aus `0–9` und `a–f` | `$#0123456789abcdefI<CR>` |

**Fabrikneue Knoten haben die Kurzadresse `0`.** Für den regulären Betrieb vergibt der Master eindeutige Kurzadressen von `1` bis `255`. Der Master ermittelt unbekannte MAC-Adressen mit der [Bus-Arbitrierung](opendomus_busscan_arbitrierung.md) (`$?A,<lowMAC>,<highMAC><CR>`). Teilen sich mehrere Knoten die Kurzadresse `0`, spricht er sie anschließend einzeln über ihre MAC an und vergibt die Kurzadressen über den [User-Parameter `U0`](opendomus_user_einstellungen_kommando_u.md).

Die direkte MAC-Adresse ist für Einzelanfragen zugelassen. Führende Nullen der 64-Bit-Kennung bleiben erhalten, die Buchstaben `a–f` werden immer kleingeschrieben. Das anschließende `I` im Beispiel ist das Kommando. Bei einer Kurzadresse erkennt der Parser erst am Großbuchstaben, ob etwa `1` oder `12` gemeint ist.

**Direkt nach `>` steht in jeder gerahmten Antwort die aktuelle dezimale Kurzadresse des Knotens.** Das gilt auch für Fehlerantworten sowie für Antworten auf MAC- und Broadcast-Anfragen. Die Zieladresse `#…` oder `?` erscheint dort nie.

Ein Broadcast darf keine konkurrierenden Textantworten auslösen. Bei `I`, `M`, `R`, `D` und beim Lesen mit `U` ist `?` daher nur mit genau einem antwortenden Knoten zulässig. Für parallele Messungen mehrerer Knoten dient `?S` mit anschließendem Einzelabruf über `D0`. `*` ist keine Broadcast-Adresse.

Im Normalfall folgt auf eine Anfrage eine Antwortzeile. Der Master prüft, ob die Kurzadresse des antwortenden Knotens und das Antwortkommando zur offenen Anfrage passen. Dabei gelten die folgenden Besonderheiten des Befehlssatzes.

| Kommando | Verhalten des Masters und der Knoten |
| --- | --- |
| `I` | `I` und `I0` liefern `I0`, `I1` liefert OD-MAC und Protokollversion, `I2` die Prüflängen. |
| `M` | Optional `W`, dann automatisch `D` ohne Ziffer. Eine neue passende Anfrage kann die Messung ablösen. |
| `R` | Einmal `W`, dann automatisch `Dk` bis `D0`. Zwischen den Frames hat der Master Vorrang. |
| `S` | Stille Messung auch bei Broadcast. Es gibt keine Antwort, auch im Fehlerfall. Ergebnis mit `D` oder `D0` abrufen. |
| `D` oder `D0` | Letzten abgeschlossenen Datensatz mit bis zu zehn Werten lesen. Alle Programme teilen sich einen Puffer. |
| `U` | Ohne Komma lesen, mit Komma schreiben. Ein Schreib-Broadcast bleibt ohne Antwort. |
| `X` | Die Anwendung bestimmt je Funktion die Mindestprüflänge und kann auf eine Antwort verzichten. Broadcasts bleiben ohne Textantwort. |
| `T` | Messauftrag stoppen. Einzelbestätigung `T`, Broadcast still. |
| `U0` | Nach erfolgreichem Adresswechsel bestätigt der Knoten mit der neuen Kurzadresse. Bei einem abgelehnten Wechsel behält er die bisherige Kurzadresse auch in der Fehlerantwort bei. |
| `A` | Beim Broadcast melden sich passende Knoten durch einen gemeinsamen HIGH-Puls auf ODB. Der Puls hat weder `>` noch Prüffeld. |
| `K` | Optionale Alarmabfrage per Broadcast `?K`. Knoten mit aktivem Alarm melden sich durch einen HIGH-Puls ohne Textantwort. |
| `Q` | Optionale Stummschaltung für die Suche. Der Broadcast `?Q` bleibt ohne Antwort. Einzelheiten dieser Erweiterung müssen die Teilnehmer vorab vereinbaren. |
| `E` | Eine vollständige Einzelanfrage mit erwarteter Textantwort erhält bei einem Fehler einen Fehlerframe (Abschnitt 4). |

Der XIAO unterstützt `K` und `Q` nicht. Bei Einzeladressierung meldet er für beide `E,1`, bei Broadcast bleibt er still.

`W` und `E` sind ausschließlich Antworten. `D` kann eine Anfrage oder eine Antwort sein. Bei automatischen Antworten auf `R` zählt die Zahl hinter `D` die verbleibenden Messungen. Als Abfrage sind nur `D` und `D0` unterstützt. Die [Messkommandos](opendomus_mess_kommandos_mrsd.md) beschreiben die Zuordnung.

## 3. Empfang und Energiebedarf

### Byteweise Auswertung im Knoten

| Zustand oder Ereignis | Aktion |
| --- | --- |
| Warten auf `$` | Alle anderen Bytes verwerfen. Ein `>` startet keinen Empfangspuffer. |
| `$` in einem beliebigen Empfangszustand | Bisherigen Teilframe verwerfen, mit diesem `$` neu beginnen und automatische Ausgaben zurückstellen. |
| Adresse vollständig | Eigene Kurzadresse, eigene MAC oder `?` weiterverarbeiten. Bei fremder oder ungültiger Adresse sofort wieder nach `$` suchen. |
| Empfang bis CR | Nur den aktuellen Frame aufnehmen. Bei `>`, unerlaubten Steuerzeichen, UART-Fehler oder Pufferüberlauf den Teilframe verwerfen und wieder nach `$` suchen. |
| CR empfangen | Bei passender Adresse den Rahmen und ein vorhandenes Prüffeld prüfen. Bei Erfolg den alten Messauftrag abbrechen. Danach Mindestprüflänge und Parameter prüfen und bei Erfolg den neuen Befehl ausführen. |

Der Master trennt das eigene Echo von Antworten mit `>`. Das Windows-Terminal prüft das Echo einschließlich etwaiger Weckbytes und CR byteweise. Ein neues `>` startet seine Antworterfassung neu. Ein `$` bricht eine unvollständige Antwort ab. Ein ungültiger Antwortframe darf weder als gültiger Messwert noch als Bestätigung gelten.

### Was spart der Startzeichenfilter?

Der Filter spart Pufferzugriffe, Auswertung und BLAKE2s-Berechnungen. Bei aktivem UART können fremde Zeichen weiterhin Interrupts auslösen. Auch ein schlafender Knoten mit Flankenweckung kann durch eine fremde Antwort aufwachen. Erst nach dem Aufwachen kann die Software das Startzeichen unterscheiden.

Bei einer fremden Adresse darf der Knoten die Auswertung dieses Frames beenden. Er muss das nächste `$` weiterhin erkennen können. Ein fremdes Ziel oder ein fehlerhafter Tag lässt den alten Messauftrag bestehen. Eine passende, korrekt gerahmte Anfrage mit gültigem optionalem Tag beendet ihn auch dann, wenn die neue Funktion anschließend `E,11` oder `E,12` meldet. Für Tiefschlaf mit abgeschaltetem UART gelten die Weckregeln in Abschnitt 5. Die tatsächliche Energieeinsparung hängt vom Mikrocontroller und seinem Schlafmodus ab.

## 4. Prüffeld und Fehlerbehandlung

### Mindestprüflängen der Anfragen

Bei Standardkommandos legt die Klasse die Einstellung fest. Bei `X` wählt die Anwendung die Mindestlänge. Die Zahlen in `U1` und `U2` bezeichnen **Prüfbytes vor der Base64-Kodierung**. Die [Identifikation mit `I2`](opendomus_identifikation_kommando_i.md) liefert beide Werte ohne vorherige Kenntnis der Mindestlängen.

| Klasse | Anfragen | Mindestlänge | XIAO ab Werk |
| --- | --- | --- | ---: |
| 0 | `I` einschließlich Unterkommandos, Bus-Scan `?A` und Stopp `T` | 0 | 0 |
| 1 | `M`, `R`, `S`, `D` | `U1` | 3 |
| 2 | `U` lesen | `U2` | 12 |
| 2 | `U` schreiben | `max(2, U2)` | 12 |
| individuell | `X` | gemäß Anwendung | 0, 3 oder 12 |

`0` als Mindestlänge erlaubt eine Anfrage ohne Tag. Bei `1` ist ein Tag erforderlich und die kleinste übertragbare Länge beträgt zwei Prüfbytes. Die Regeln gelten auch für Broadcasts. Für einen Schreibzugriff auf `U2` gilt der bisherige Wert.

### Berechnung und Prüfung

Bei vorhandenem Tag berechnet der Sender BLAKE2s mit der gewünschten Ausgabelänge von 2 bis 16 Byte über die unveränderten ASCII-Bytes **vom Startzeichen einschließlich bis vor `@`**. Weckbytes, `@`, Tag, CR und LF zählen nicht mit. Die Schreibweise der Daten bleibt unverändert. Das Ergebnis wird als Standard-Base64 mit `+` und `/` ohne `=` übertragen. Ein gekürzter 32-Byte-Hash ergibt einen anderen Wert.

1. Ohne Prüfsumme folgt CR direkt auf das Kommando oder die Nutzdaten. Ist für das Kommando eine Prüfsumme vorgeschrieben, darf der Knoten die Anfrage ohne Tag nicht ausführen.
2. Mit Prüfsumme steht genau ein `@` vor dem Tag. Ein einzelnes `@` direkt vor CR oder mehrere `@` sind Formatfehler. Solche Frames werden still verworfen.
3. Einen vorhandenen Tag strikt dekodieren. Unzulässig sind fremde Zeichen, Padding, eine Länge mit Rest 1 bei Division durch 4, gesetzte ungenutzte Endbits oder eine dekodierte Länge außerhalb von 2 bis 16 Byte.
4. Bei einer Anfrage muss die **dekodierte Bytezahl** die Mindestlänge des Kommandos erreichen. Für Antworten gilt die folgende Regel. Empfohlen sind [3 Byte für Messwertantworten und 12 Byte für kritische Stellbefehle](der_opendomus_bus_einleitung_motivation.md#prüflänge-auswählen-und-prüfen). Für die Prüfung BLAKE2s mit der tatsächlich übertragenen Bytezahl berechnen und alle Prüfbytes vergleichen.

**Prüflänge der Antwort.** Ohne Tag in der Anfrage entfallen Tag und `@` auch in der Antwort. Mit Tag berechnet der Knoten für jede Antwort einen eigenen Tag mit mindestens der Prüflänge der Anfrage und der konfigurierten Antwortmindestlänge. Das gilt auch für `W` und sämtliche späteren Datenframes bei `M` und `R`. Erfordert die Anwendung geprüfte Messwerte, muss bereits die auslösende Anfrage einen Tag enthalten. Der Master verwirft Antworten mit abweichendem Prüfmodus oder zu kurzem Tag. Der XIAO verwendet bei dekodierbarem Tag genau die Prüflänge der Anfrage. `U1` und `U2` sind Mindestlängen für Anfragen. Bei der Fehlermeldung zu einem zu kurzen, aber gültigen Tag verlängert der XIAO den Antworttag daher nicht.

**Fehler bei einer Einzelanfrage an die eigene Kurzadresse oder MAC.** Bei ungültiger Base64-Kodierung oder falscher Prüfsumme antwortet der Knoten mit `E,10`, bei fehlendem Pflicht-Tag oder einem zu kurzen zulässigen Tag mit `E,11`. Auch Fehlerantworten tragen nur dann einen Tag, wenn die Anfrage einen enthielt. Bei nicht dekodierbarem Tag gilt die konfigurierte Fehlerprüflänge. Das Kommando wird nicht ausgeführt. Die Ausnahmen für stille Kommandos, Broadcasts und den Rahmenfilter stehen im nächsten Abschnitt.

### Fehlerframe für alle Knotentypen

`E` kennzeichnet eine Antwort. Der Master braucht dafür keinen eigenen Fehlerabruf. Kann ein Knoten eine korrekt gerahmte Einzelanfrage mit erwarteter Textantwort nicht ausführen, sendet er genau einen Fehlerframe. `S` und Broadcasts bleiben auch bei Fehlern ohne Fehlerframe. Bei `X` kann die Anwendung still bleiben. Ein passendes `E` beendet die Erwartung für die betroffene Anfrage. Ein `E,10` zu einem fehlerhaft übertragenen Stoppbefehl bestätigt keinen Abbruch. Die alte Serie läuft nach der Ruhezeit weiter.

```text
><Kurzadresse>E,<Fehlernummer>[@<Tag>]<CR>
```

Die Nummer ist eine **positive Dezimalzahl** ohne Vorzeichen und ohne führende Nullen. Die Schreibweise auf dem Bus ist ein einzelnes großes `E`. Klartext kann der Master lokal ergänzen. Die Kurzadresse bleibt bei einer abgelehnten Änderung unverändert. Für Fehler gelten die gleichen Antwortfristen und die oben beschriebene Tag-Regel. Bei einem nicht dekodierbaren Tag verwendet der XIAO drei Prüfbytes.

| Frameinhalt | Bedeutung | Beispiel |
| --- | --- | --- |
| `E,1` | Kommando unbekannt oder nicht implementiert | Ein Knoten ohne Aktorfunktion erhält ein gültig geprüftes `X`. |
| `E,2` | Unterkommando, Programm, Register oder Parameterindex nicht unterstützt | Der Master fordert mit `D1` bis `D9` ein weiteres Messregister an. Auch reservierte `I3` bis `I9` fallen hierunter. |
| `E,10` | Tag falsch oder nicht dekodierbar | Prüfsumme stimmt nicht mit der Anfrage überein. |
| `E,11` | Pflicht-Tag fehlt oder ist zu kurz | Messbefehl ohne Tag bei `U1=3`. |
| `E,12` | Syntax oder Wert unzulässig | `D10` hat zwei Ziffern, `U0,256` liegt außerhalb des Wertebereichs. |
| `E,13` | Speicherung fehlgeschlagen | Der zurückgelesene Parameterblock stimmt nicht mit den Schreibdaten überein. |
| `E,20` | Register vorhanden, noch kein Ergebnis | `D0` nach Neustart vor der ersten Messung. |
| `E,21` | Knoten oder Messwertpuffer beschäftigt | Der XIAO V0.3 beendet den laufenden Messauftrag. |
| `E,22` | Datenleitung bleibt LOW | Kurzschluss nach GND oder fehlender Pull-up möglich |
| `E,23` | Sensor antwortet nicht | Kein Präsenzimpuls bei 1-Wire |
| `E,24` | Messwert zu hoch | Oberhalb des Messbereichs |
| `E,25` | Messwert zu niedrig | Unterhalb des Messbereichs |
| `E,26` | Zeitüberschreitung | Wandlung nach Ablauf der Wartezeit nicht fertig |
| `E,27` | Prüfsumme der Sensordaten falsch | CRC der ROM-Adresse oder des Scratchpads |
| `E,28` | Treiberfehler | Initialisierung fehlgeschlagen |
| `E,29` | Sensortyp unbekannt oder falsch | DS18S20 an einem als TMP konfigurierten Eingang |
| `E,30` | Ungültige Sensordaten | Widersprüchliche Zähler trotz gültiger CRC |
| `E,31` | Unverträgliche Sensorkonfiguration | Falsche Betriebsart |
| `E,32` | Versorgungsspannung außerhalb des zulässigen Bereichs | Unterspannung gemessen |
| `E,33` | Kalibrierung fehlt oder ist ungültig | Kalibrierwerte beschädigt |
| `E,34` | Interner Sensorfehler | Selbsttest fehlgeschlagen |
| `E,35` | Veralteter Messwert | Zulässiges Datenalter überschritten |
| 36–39 | Reserviert für weitere Messfehler | Noch nicht senden |

**Dieselben Fehlernummern gelten in Messfeldern.** Bei einem einzelnen fehlerhaften Kanal bleibt die Antwort ein gewöhnlicher Datenframe. Der Knoten schreibt `Err<Nummer>` an die betroffene Position. In `>9D,Err23,,,,18.188` fehlt die Antwort an Kanal 1, Kanal 2 bis 4 sind deaktiviert und Kanal 5 liefert 18,188 °C. Der Tag schützt den gesamten Frame einschließlich aller Kommas und Fehlertexte. Für den Ablauf gilt [Abschnitt 10 des Vertrags](protocol_contract.md#10-fehler).

Beispiel mit Knoten 5 und `U1=0` vor der ersten Messung. Nur der gemeinsame Puffer ist vorhanden.

```text
$5D1<CR>    →    >5E,2<CR>
$5D0<CR>    →    >5E,20<CR>
```

Für den Wechsel des Messauftrags gilt die [Prüfreihenfolge des Vertrags](protocol_contract.md#4-empfang-und-abbruch). Bei fremder oder ungültiger Adresse, unvollständigem Frame, Überlauf, UART-Fehler, leerem oder mehrfachem Prüffeld erfolgt keine Antwort. Nach erfolgreicher Rahmen- und Tag-Prüfung meldet ein unbekanntes Kommando bei Einzeladressierung immer `E,1`, auch wenn der Buchstabe für eine spätere Erweiterung vorgesehen ist. Das gilt auch für einzeln adressierte `A`, `K` oder `Q`, wenn das Gerät sie in dieser Form nicht unterstützt. Der absichtlich stille Messstart `S` bleibt still. Broadcasts lösen nie Fehlerframes aus. Das verhindert gleichzeitig gesendete Fehlerantworten. Ein Fehlertext wie `Err123` in einem einzelnen Messfeld gehört zum Datensatz und ist kein Fehlerframe.

Die Prüfsumme ohne Schlüssel dient der Erkennung von Übertragungsfehlern. Sie authentifiziert den Absender nicht und verhindert keine Wiederholung eines Befehls.

## 5. Wecken, Antworten und Schlafen

Bei 8N1 umfasst ein Zeichen zehn Bit. Die Zeichenzeit in Sekunden ist `Tz = 10 / Baudrate`. Die Zeitgrenzen gelten auf der Leitung. Bezugspunkt für Antworten ist das Ende des Stoppbits des Anfrage-CR. Der Master gibt den Bus danach sofort frei. Ein optionales LF verschiebt den Bezugspunkt nicht.

| Vorgang | Zeit in Zeichenzeiten | 9.600 Baud (Standard) | 38.400 Baud (Rechenbeispiel) |
| --- | ---: | ---: | ---: |
| Frühester Antwortbeginn | 3 Tz | 3,125 ms | 0,781 ms |
| Frühester Schlaf nach Inaktivität | 30 Tz | 31,250 ms | 7,813 ms |
| Spätester regulärer Antwortbeginn bzw. Ende des Pulsfensters | 100 Tz | 104,167 ms | 26,042 ms |

`Tz` bezeichnet die Zeichenzeit. `T` ist der Stoppbefehl. Die Millisekundenwerte sind gerundet. Für Timer direkt mit der Baudrate rechnen und Mindestzeiten aufrunden.

### Wann darf ein Knoten schlafen?

Der Knoten steuert seinen Energieverbrauch selbst. Jede Busaktivität setzt die Inaktivitätsfrist zurück, auch ein fremder Frame oder ein Weckbyte. Ein schlaffähiger Knoten wählt eine Frist von 30 bis 100 Tz (31,25 bis etwa 104,17 ms bei 9.600 Baud). Nach deren Ablauf darf er schlafen, wenn kein Messauftrag und keine Antwort mehr ausstehen. Braucht seine Anwendung weiterhin den Prozessortakt, darf er wach bleiben.

**Die 30 ms Sendepause und die 30 Zeichenzeiten bis zum frühesten Schlaf haben verschiedene Aufgaben.** Nach `W` und zwischen den Datenframes einer Serie muss der Knoten auch bei längerer Busruhe weiter auf `$` hören. Das gilt ebenso während der stillen Messung `S`. Ein schlafender Knoten ohne offenen Auftrag kann dagegen durch die Weckfolge des Masters oder eine lokale Quelle wie einen Zeitgeber aufwachen.

### Wecken

Ist der Empfänger sicher wach, kann die Anfrage direkt mit `$` beginnen. Kann der UART schlafen, sendet der Master vor der Anfrage eine Folge von Nullbytes (`0x00`). Die erste Flanke weckt den Knoten. Bis zum Startbit von `$` muss der UART vollständig empfangsbereit sein. Ein dabei verlorenes Weckbyte ist unschädlich, ein verlorenes `$` macht die Anfrage unlesbar.

Ein XIAO im STANDBY verwendet den [externen Interrupt](https://developerhelp.microchip.com/xwiki/bin/view/products/mcu-mpu/32bit-mcu/sam/samd21-mcu-overview/peripherals/eic/) am UART-Eingang D7. Schon der LOW-Pegel eines Startbits kann ihn aufwecken. Die Hardware erkennt zu diesem Zeitpunkt noch keinen Bytewert. Auch Störungen oder fremde Frames können deshalb kurz wecken. Erst eine vollständige gültige Anfrage löst eine Aktion aus.

Die Anzahl der Weckbytes richtet sich nach der längsten gemessenen Aufwachzeit einschließlich UART-Start und einer Reserve. Bei lückenloser Übertragung muss `Anzahl × Tz` diese Zeit abdecken. Für 2 ms einschließlich Reserve reichen bei 9.600 Baud zwei Nullbytes, bei 38.400 Baud sind acht nötig. Bei dieser Variante folgt `$` unmittelbar.

Das [Windows-Terminal](../code/terminal/od_term_de.md) sendet bei 9.600 Baud vor regulären Anfragen drei Nullbytes und wartet nach dem letzten Stoppbit etwa 10 ms bis zum `$`. So stehen ab der ersten Flanke rund 13,1 ms zum Aufwachen zur Verfügung. Die Pause muss unter der kürzesten Ruhezeit des Knotens bleiben, damit er vor dem Startzeichen wach bleibt.

### Antwortfenster und Busruhe

**Vorrang des Masters.** Vor einer neuen Masterübertragung mindestens 15 ms Busruhe und das jeweilige Antwortfenster beachten. Die erste Flanke einer Weckfolge zählt bereits als Sendebeginn. Das Terminal wartet 16 ms ab beobachteter Aktivität. Nach `W` und vor jedem weiteren automatischen Datenframe hält der Knoten mindestens 30 ms Ruhe ein (XIAO 50 ms). Neue Busaktivität startet diese Ruhezeit erneut. Bei einem sicher wachen Einzelziel soll der Master die Übernahme 15 bis 25 ms nach dem Antwort-CR direkt mit `$` beginnen. Der Befehl darf über die Pause hinausreichen. Eine vollständige passende Anfrage mit gültigem optionalem Tag beendet die alte Messung einschließlich `S`. Einzelheiten und Ausnahmen stehen im [Vertrag](protocol_contract.md#3-timing-und-buszugriff).

* **Unmittelbare Antwort.** Das Startbit des `>` liegt zwischen 3 Tz und 100 Tz nach dem Anfrage-CR. Die Grenze gilt für den Beginn. Bis der UART das erste Byte meldet, vergeht noch etwa eine Zeichenzeit. Der Master berücksichtigt zusätzlich die lokale Verarbeitungslatenz und wartet bei begonnener Antwort bis CR oder zum Abbruch. Für `M` ohne `W` darf die direkte Antwort bis unmittelbar vor 300 ms beginnen. Für angekündigte Daten bei `M` und `R` gelten die Zeiten der [Messkommandos](opendomus_mess_kommandos_mrsd.md).
* **Arbitrierungs- und Alarmpulse.** Für `?A` gelten bei 9.600 Baud die Zeitvorgaben der [Bus-Arbitrierung](opendomus_busscan_arbitrierung.md). Nach mindestens 5 ms Wartezeit folgen bei einem Treffer 30 ms HIGH. Der XIAO beginnt nach etwa 5,5 ms. Das Windows-Terminal wartet ab dem Echoende 65 ms. Das reicht für den XIAO. Knoten mit einem späteren Pulsbeginn können beim Scan übersehen werden. Die festen Zeiten sind auf 38.400 Baud nicht übertragbar. Bei der optionalen Alarmabfrage `?K` beginnt der HIGH-Puls frühestens nach 3 Tz, dauert üblicherweise 10 bis 50 Tz und endet innerhalb des 100-Tz-Fensters. Der Master überwacht den Pegel während des jeweiligen Auswertefensters und wertet die Pulse getrennt vom ASCII-Empfang aus. Mehrere Pulse dürfen sich überlagern.
* **Abgebrochene Frames.** Frames möglichst lückenlos senden. Nach 30 Tz ohne Aktivität muss der Knoten einen unvollständigen Frame verwerfen. Das Windows-Terminal lässt für den USB-Empfang 48 ms zu. Diese Frist gilt für eine Pause innerhalb des Frames, nicht für dessen Gesamtdauer. Eine lange Antwort kann insgesamt mehr als 100 Tz benötigen. Auch nach einem Überlauf wartet der Master auf das Ende der laufenden Übertragung oder auf diese Ruhezeit, bevor er wieder sendet.

### Besonderheit bei der Gerätesuche

Der XIAO und das Windows-Terminal verwenden zur Suche ausschließlich `A`. Bei Geräten mit der optionalen Erweiterung `Q` kann eine Stummschaltung beim Einschlafen enden. Bei einem Suchfenster von mehr als 30 Tz kann ein Knoten mit 30 Tz Ruhezeit seine Stummschaltung bereits verlieren. **Für die Suche empfiehlt sich deshalb**, bereits gefundene Kennungen durch die Auswahl der nachfolgenden MAC-Bereiche für `A` auszuschließen. Bei aufsteigender Suche beginnt der nächste Bereich oberhalb der zuletzt gefundenen Kennung. Nach der größten 64-Bit-Kennung ist die Suche beendet.

## 6. Umsetzung auf Arduino und Zephyr

Ein gemeinsamer Parser kann je ein Byte verarbeiten und seinen Zustand zwischen Aufrufen behalten. Die UART-Schnittstelle muss keine ganzen Zeilen liefern. V0.3 legt keine einheitliche maximale Framelänge für alle Geräte fest. Master und Knoten müssen die kleinere ihrer jeweiligen Grenzen einhalten. Für den [XIAO-Testknoten](../code/arduino/xiao_samd21_test/README.md#protokoll-und-gerätekennung) gelten die folgenden Grenzen.

| Richtung | Statischer Puffer | Höchstlänge auf dem Bus einschließlich Startzeichen, Prüffeld und CR |
| --- | ---: | ---: |
| Anfrage an den XIAO | 224 Byte | 224 Byte. CR wird direkt verarbeitet. |
| Antwort des XIAO | 224 Byte | 223 Byte. Ein Byte bleibt für das interne Nullzeichen frei. |

Die Eingabegrenze des Windows-Terminals liegt bei 1.024 Zeichen. Für Anfragen an den XIAO gilt seine kleinere Empfangsgrenze. Bei zwölf Prüfbytes benötigt das Prüffeld 17 Zeichen mit `@`. Damit bleiben bei einer Anfrage an den XIAO bis zu 205 Zeichen für Zieladresse, Kommando und Parameter zusammen. Für den letzten Datensatz aus `M`, `R` oder `S` gibt es einen separaten gemeinsamen RAM-Puffer von 224 Byte.

* **Arduino.** Bei Verwendung der Arduino-Standardfunktionen in `loop()` die verfügbaren Bytes über [`available()`](https://docs.arduino.cc/language-reference/en/functions/communication/serial/available/) und [`read()`](https://docs.arduino.cc/language-reference/en/functions/communication/serial/read/) vom Hardware-UART abholen. Der [XIAO-Sketch](../code/arduino/xiao_samd21_test/xiao_samd21_test.ino) liest Status und Daten direkt von SERCOM4, um UART-Fehler zu erkennen. Fristen unabhängig vom Byteempfang prüfen. Für eine ausstehende Antwort einen Sendetermin vormerken, damit die Schleife weiterlaufen kann.
* **Zephyr.** Für einen ersten Test liefert `uart_poll_in()` einzelne Bytes ohne Blockieren. Für den stromsparenden Betrieb je nach Treiber die [Interrupt- oder die asynchrone UART-API](https://docs.zephyrproject.org/latest/hardware/peripherals/uart.html) wählen. Auf demselben UART nur eine der beiden verwenden. Im Callback Daten sichern und die Verarbeitung an einen Thread übergeben. Weckquelle und UART-Wiederanlauf für den gewählten Schlafzustand prüfen.

### Kurze Funktionstests

Die folgenden Bytefolgen testen den Parser. Bei Tests auf der Leitung müssen zwischen Antwort und neuer Masteranfrage die vorgeschriebenen Ruhezeiten eingehalten werden.

| Eingabe am Knoten mit Adresse 1 | Erwartung |
| --- | --- |
| `>2D0,21.4@xxxx<CR>$1D0@YSIi<CR>` | Fremde Antwort ohne Prüfung ignorieren, danach die gültige Anfrage erkennen. |
| `$#0123456789abcdefI<CR>` | Nur bei passender MAC und erlaubter Anfrage ohne Tag identifizieren. |
| `$#0123456789ABCDEFI<CR>` | Großbuchstaben in der MAC sind unzulässig. |
| `$12D0<CR>` | Stumm bleiben. Adresse 12 gehört einem anderen Knoten. |
| `$1D0<CR>` | Bei erlaubtem Verzicht ohne Tag antworten. Bei vorgeschriebenem Tag mit `>1E,11<CR>` antworten. |
| `$1D0@YSIj<CR>` | Prüfsumme falsch. Mit `E,10` und drei Prüfbytes antworten, da der Tag zu drei Bytes dekodierbar ist. |
| `$1D0@<CR>` | Leeres Prüffeld als Formatfehler verwerfen. |
| `$1D0@YS$1D0@YSIi<CR>` | Am zweiten `$` neu beginnen und nur die vollständige Anfrage bearbeiten. |
